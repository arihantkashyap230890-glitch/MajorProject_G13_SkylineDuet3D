// SkylineDuet3D_Merged.cpp
// Consolidated source: uses the expanded Release/Monolith implementation.
// Static function comparison found no function definitions unique to the
// older source; the expanded source contains its function set plus added systems.
// Build and runtime validation require the original Raylib/Windows dependencies.

#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#if defined(_WIN32)
#define CloseWindow CloseWindowWinAPI
#define ShowCursor ShowCursorWinAPI
#define DrawText DrawTextWinAPI
#define LoadImage LoadImageWinAPI
#define DrawTextEx DrawTextExWinAPI
#define PlaySound PlaySoundWinAPI
#define WIN32_LEAN_AND_MEAN
#define NOGDI
#include <windows.h>
#undef CloseWindow
#undef ShowCursor
#undef DrawText
#undef LoadImage
#undef DrawTextEx
#undef PlaySound
#ifdef Rectangle
#undef Rectangle
#endif
#ifndef RGB
#define RGB(r,g,b) ((COLORREF)(((BYTE)(r)|((WORD)((BYTE)(g))<<8))|(((DWORD)(BYTE)(b))<<16)))
#endif
#ifndef GetRValue
#define GetRValue(c) ((BYTE)(c))
#define GetGValue(c) ((BYTE)(((WORD)(c)) >> 8))
#define GetBValue(c) ((BYTE)((c)>>16))
#endif
#endif
#include <mmsystem.h>
#undef PlaySound
#include <objbase.h>
#include <algorithm>
#include <cmath>
#include <sstream>
#include <string>
#include <vector>
#include <stdarg.h>
#include <stdio.h>
#include <time.h>

// ============================================================================
// COMPILER LINKING STUBS FOR OLD MINGW GCC COMPATIBILITY WITH NEW RAYLIB LIB
// ============================================================================
extern "C" {
    void sincos(double x, double *s, double *c) {
        *s = sin(x);
        *c = cos(x);
    }
    void sincosf(float x, float *s, float *c) {
        *s = sinf(x);
        *c = cosf(x);
    }
    int __mingw_vsscanf(const char *s, const char *format, va_list arg) {
        return vsscanf(s, format, arg);
    }
    FILE * __acrt_iob_func(unsigned index) {
        return &_iob[index];
    }
    FILE * (*_imp____acrt_iob_func)(unsigned) = __acrt_iob_func;
}

// PI and DEG2RAD are already defined by raylib.h

// ============================================================================
// ENUMS & CUSTOMIZATION DATA
// ============================================================================
enum class Phase { Ready, Running, Paused, Won, Customization, LevelSelect, CharacterSelect, SkillTree, WeaponShop, CarShop };
enum class StoryMoment { None, Intro, Gameplay, Choice, Cliffhanger };
enum ShoesType { SHOES_SNEAKERS, SHOES_LOAFERS, SHOES_BOOTS, SHOES_FORMALS, SHOES_SPORTS };
enum BodyType { BODY_ATHLETIC, BODY_CURVY, BODY_SLIM, BODY_TALL, BODY_COUNT };
enum HairStyle { HAIR_BOB, HAIR_PONYTAIL, HAIR_SHORT, HAIR_LONG, HAIR_SPIKY, HAIR_COUNT };
enum OutfitStyle { OUTFIT_FULLSUIT, OUTFIT_CROPTOP, OUTFIT_SPORTY, OUTFIT_STREET, OUTFIT_COUNT };
enum ColorPreset { COLOR_CRIMSON, COLOR_MINT, COLOR_VIOLET, COLOR_GOLD, COLOR_NEON, COLOR_BLACK, COLOR_COUNT };

const char* BODY_NAMES[] = { "Athletic", "Curvy", "Slim", "Tall" };
const char* HAIR_NAMES[] = { "Bob", "Ponytail", "Short", "Long", "Spiky" };
const char* OUTFIT_NAMES[] = { "Full Suit", "Crop Top", "Sporty", "Street" };
const char* COLOR_NAMES[] = { "Crimson", "Mint", "Violet", "Gold", "Neon", "Black" };
const char* SHOES_NAMES[] = { "Sneakers", "Loafers", "Boots", "Formals", "Sports"};
// ============================================================================
// GAME STRUCTURES & 3D MATH
// ============================================================================
struct Vec3 { float x; float y; float z; };

static inline Vector3 toRaylib(Vec3 v) { return Vector3{v.x, v.y, v.z}; }

struct GameCamera {
    Vec3 position;
    Vec3 target;
    Vec3 forward;
    Vec3 right;
    Vec3 up;
    float focal;
};

struct Building { float x; float z; float width; float depth; float top; COLORREF color; COLORREF trim; int textureType; };
struct Obstacle { float x; float z; float width; float depth; float bottom; float top; COLORREF color; COLORREF trim; bool climbable; std::string kind; };
struct SurfaceHit { bool found; float top; float minX; float maxX; float minZ; float maxZ; bool climbable; };
struct DialogueLine { std::string text; float timer; COLORREF color; };
struct CinematicLine { std::string speaker; std::string text; float duration; COLORREF color; };
struct StoryChapter {
    std::string title;
    std::string subtitle;
    std::string objective;
    std::string villain;
    std::string cliffhanger;
    std::string choicePrompt;
    std::string choiceA;
    std::string choiceB;
    std::string choiceImpactA;
    std::string choiceImpactB;
    std::vector<CinematicLine> intro;
    std::vector<CinematicLine> beats;
    float skyAngle;
    float weatherBias;
    float dronePressure;
    COLORREF tint;
    int cameraStyle;
    bool betrayal;
    bool finale;
};
struct Cloud { Vec3 position; float width; float height; float speed; };
struct Token { Vec3 position; bool collected; };
struct FlyingCar { Vec3 position; Vec3 velocity; float length; COLORREF color; bool active; };
struct StreetVehicle { Vec3 position; float heading; float speed; COLORREF color; bool occupied; int carType; int speedLevel; int nitroLevel; float roll; float pitch; bool drifting; };
struct RainDrop { Vec3 position; float length; float speed; };
struct Particle { Vec3 position; Vec3 velocity; float life; COLORREF color; bool active; };
struct Checkpoint { float x; std::string label; };
struct Plane { Vec3 position; Vec3 velocity; float rotation; float scale; COLORREF fuselage; COLORREF wing; bool active; };
struct Sun { Vec3 position; float radius; float intensity; };
struct RooftopDetail { Vec3 position; int type; float rotation; };
struct Dragon {
    Vec3 position;
    Vec3 velocity;
    float flapPhase;
    float fireTimer;
    bool fireSoundTriggered;
    bool active;
};
struct Tree { Vec3 position; float height; float trunkWidth; float canopyRadius; COLORREF trunkColor; COLORREF leafColor; };
struct Bird { Vec3 position; Vec3 velocity; float flap; float scale; COLORREF color; };
struct PowerUp { Vec3 position; std::string type; bool collected; float rotation; };
struct EnergyDrink { Vec3 position; bool collected; float rotation; };
struct Puddle { Vec3 position; float radius; };
struct HackTerminal { Vec3 position; bool used; float rotation; int missionId; };

#define STORY_CHAPTER_COUNT 7
static StoryChapter STORY_CHAPTER_DATA[STORY_CHAPTER_COUNT];

static int storyChapterForLevel(int s, int l) {
    if (s == 0) {
        if (l == 0) return 0; if (l == 2) return 1; if (l == 4) return 2;
    } else if (s == 1) {
        if (l == 0) return 3; if (l == 4) return 4; if (l == 9) return 5;
    } else if (s == 2) {
        if (l == 0) return 6;
    }
    return 0;
}

static bool isStoryMission(int s, int l) {
    if (s == 0) return (l == 0 || l == 2 || l == 4);
    if (s == 1) return (l == 0 || l == 4 || l == 9);
    if (s == 2) return (l == 0);
    return false;
}

static StoryChapter& currentStoryChapter();
static void clearStoryRuntime();

static void initStoryContent() {
    COLORREF solCol = RGB(100, 255, 255);
    COLORREF nayaCol = RGB(255, 100, 200);

    // Chapter 0: THE INITIATION
    STORY_CHAPTER_DATA[0].title = "THE INITIATION";
    STORY_CHAPTER_DATA[0].choicePrompt = "A security perimeter is forming ahead. Sol suggests a risky shortcut across the 'Gap of No Return'.";
    STORY_CHAPTER_DATA[0].choiceA = "TRUST SOL: Attempt the leap.";
    STORY_CHAPTER_DATA[0].choiceB = "PLAY IT SAFE: Find a side alley.";
    STORY_CHAPTER_DATA[0].choiceImpactA = "TRUST INCREASED: The bond deepens.";
    STORY_CHAPTER_DATA[0].choiceImpactB = "RESOLVE INCREASED: Caution pays off.";
    STORY_CHAPTER_DATA[0].beats = {
        {"Sol", "Focus on the breathing, Naya. Rhythm is key.", 3.5f, solCol},
        {"Naya", "I know, Sol. Just feels good to finally be out here.", 3.0f, nayaCol},
        {"Sol", "District surveillance is low tonight. Make it count.", 3.0f, solCol}
    };

    // Chapter 1: ROOFTOP RECKONING
    STORY_CHAPTER_DATA[1].title = "ROOFTOP RECKONING";
    STORY_CHAPTER_DATA[1].choicePrompt = "A damaged patrol drone is trailing smoke. Sol wants to extract its data core, but the police are closing in.";
    STORY_CHAPTER_DATA[1].choiceA = "SALVAGE: Risk capture for data.";
    STORY_CHAPTER_DATA[1].choiceB = "EVADE: Forget the drone, keep moving.";
    STORY_CHAPTER_DATA[1].choiceImpactA = "CLARITY GAINED: System secrets revealed.";
    STORY_CHAPTER_DATA[1].choiceImpactB = "TRUST INCREASED: Sol appreciates your focus.";
    STORY_CHAPTER_DATA[1].beats = {
        {"Naya", "They're tightening the perimeter. Did you see that drone?", 3.5f, nayaCol},
        {"Sol", "Ignore it. Stay on the line. Speed is our only defense.", 3.0f, solCol},
        {"Naya", "Almost there. I can see the Cyber District lights!", 3.0f, nayaCol}
    };

    // Chapter 2: NEON SHADOWS
    STORY_CHAPTER_DATA[2].title = "NEON SHADOWS";
    STORY_CHAPTER_DATA[2].choicePrompt = "A contact offers an experimental 'Sync Overdrive' chip. It promises power but looks unstable.";
    STORY_CHAPTER_DATA[2].choiceA = "INSTALL: Boost performance now.";
    STORY_CHAPTER_DATA[2].choiceB = "DECLINE: Too risky for the duet.";
    STORY_CHAPTER_DATA[2].choiceImpactA = "RESOLVE INCREASED: Pure speed gained.";
    STORY_CHAPTER_DATA[2].choiceImpactB = "TRUST INCREASED: You value the partnership.";
    STORY_CHAPTER_DATA[2].beats = {
        {"Sol", "The signal is strongest here. Watch for police activity.", 3.5f, solCol},
        {"Naya", "I see 'em. Sol, they're using interceptors now!", 3.0f, nayaCol},
        {"Sol", "Maintain sync. We're ghosting them.", 3.0f, solCol}
    };

    // Chapter 3: PINNACLE ASCENT
    STORY_CHAPTER_DATA[3].title = "PINNACLE ASCENT";
    STORY_CHAPTER_DATA[3].choicePrompt = "The climb is grueling. Sol's leg is cramping. Do you push her to keep up or slow down?";
    STORY_CHAPTER_DATA[3].choiceA = "PUSH: No time to waste.";
    STORY_CHAPTER_DATA[3].choiceB = "SUPPORT: We stay together.";
    STORY_CHAPTER_DATA[3].choiceImpactA = "RESOLVE INCREASED: No pain, no gain.";
    STORY_CHAPTER_DATA[3].choiceImpactB = "TRUST INCREASED: Unbreakable bond.";
    STORY_CHAPTER_DATA[3].beats = {
        {"Naya", "It's a long way up. You ready for this?", 3.5f, nayaCol},
        {"Sol", "The higher we go, the thinner the air. Watch your stamina.", 3.0f, solCol},
        {"Naya", "The view is incredible... and terrifying.", 3.0f, nayaCol}
    };

    // Chapter 4: RESERVE OVERDRIVE
    STORY_CHAPTER_DATA[4].title = "RESERVE OVERDRIVE";
    STORY_CHAPTER_DATA[4].choicePrompt = "A heavy guard drone blocks the extraction point. One of you can distract it while the other escapes.";
    STORY_CHAPTER_DATA[4].choiceA = "DECOY: Naya takes the heat.";
    STORY_CHAPTER_DATA[4].choiceB = "DUET: We fight through together.";
    STORY_CHAPTER_DATA[4].choiceImpactA = "CLARITY GAINED: Naya sees the truth.";
    STORY_CHAPTER_DATA[4].choiceImpactB = "RESOLVE INCREASED: Strength in numbers.";
    STORY_CHAPTER_DATA[4].beats = {
        {"Sol", "Energy reserves are fluctuating. We need to be efficient.", 3.5f, solCol},
        {"Naya", "Efficiency is boring! Let's just go fast!", 3.0f, nayaCol},
        {"Sol", "Naya, this isn't a race, it's an extraction.", 3.0f, solCol}
    };

    // Chapter 5: GRANDMASTER TRIAL
    STORY_CHAPTER_DATA[5].title = "GRANDMASTER TRIAL";
    STORY_CHAPTER_DATA[5].choicePrompt = "The Council offers Grandmaster status to only one runner. Who should take the title?";
    STORY_CHAPTER_DATA[5].choiceA = "SELF: Naya takes the title.";
    STORY_CHAPTER_DATA[5].choiceB = "PARTNER: Sol takes the title.";
    STORY_CHAPTER_DATA[5].choiceImpactA = "RESOLVE INCREASED: Ambition rules.";
    STORY_CHAPTER_DATA[5].choiceImpactB = "TRUST INCREASED: Absolute loyalty.";
    STORY_CHAPTER_DATA[5].beats = {
        {"Naya", "Last stretch. My legs are burning.", 3.5f, nayaCol},
        {"Sol", "Trust the link. I've got your rhythm.", 3.0f, solCol},
        {"Naya", "Grandmaster status... here we come.", 3.0f, nayaCol}
    };

    // Chapter 6: SMOG FACTORY INFILTRATION
    STORY_CHAPTER_DATA[6].title = "SMOG FACTORY INFILTRATION";
    STORY_CHAPTER_DATA[6].choicePrompt = "The core is unstable. You can either download the server data or vent the toxins to save the city.";
    STORY_CHAPTER_DATA[6].choiceA = "DATA: The mission comes first.";
    STORY_CHAPTER_DATA[6].choiceB = "LIVES: People over profit.";
    STORY_CHAPTER_DATA[6].choiceImpactA = "CLARITY GAINED: Cold calculation.";
    STORY_CHAPTER_DATA[6].choiceImpactB = "TRUST INCREASED: The human element.";
    STORY_CHAPTER_DATA[6].beats = {
        {"Sol", "The air quality is atrocious. Filters on.", 3.5f, solCol},
        {"Naya", "It smells like old oil and regret. Let's get out of here.", 3.0f, nayaCol},
        {"Sol", "Silo ahead. This is the heart of the operation.", 3.0f, solCol}
    };
}
struct GrappleAnchor { Vec3 position; };
static std::vector<GrappleAnchor> gGrappleAnchors;

enum class HazardType { Barrel, Substation };
struct Hazard {
    Vec3 position;
    HazardType type;
    bool triggered = false;
    float activeTimer = 0.0f;
    float rotation = 0.0f;
};
static std::vector<Hazard> gHazards;

struct RadioTrack {
    std::string name;
    std::string fileName;
};
static std::vector<RadioTrack> gRadioTracks;

struct PoliceVehicle {
    Vec3 position;
    float heading;
    float speed;
    bool active;
    int targetIndex;
    float searchTimer;
    float health;
    float flashTimer;
};

struct Pedestrian {
    Vec3 position;
    float heading;
    float speed;
    int bodyType;
    int outfitType;
    COLORREF outfitColor;
    float bob;
};

struct SafeHouse {
    Vec3 position;
    std::string name;
    bool unlocked;
};

enum class MissionType { None, Delivery, Hacking };
struct Mission {
    MissionType type = MissionType::None;
    bool active = false;
    Vec3 targetPos = { 0, 0, 0 };
    float timer = 0.0f;
    int reward = 0;
    int targetIndex = -1; 
    float progress = 0.0f;
};

struct GhostFrame {
    Vec3 position;
    float facing;
};

struct GhostRun {
    float bestTime;
    std::vector<GhostFrame> frames;
};

struct LevelDef {
    std::string name;
    std::string taskDesc;
    float finishX;
    int targetTokens;
    float timeLimit;
    float minSync;
    float minStamina;
    bool noDroneHits;
    float speedThreshold;
    int targetSyncLeaps;
    COLORREF themeColor;
};

struct Humanoid {
    COLORREF skin;
    COLORREF suit;
    COLORREF hair;
    COLORREF trim;
    COLORREF gear;
    int bodyType;
    int hairStyle;
    int outfitStyle;
    COLORREF visorColor;
    float bobVal;
    float slideTimer;
    
    float bodyLean = 0.0f;
    float armIntensity = 0.0f;
    float impactSquash = 0.0f;
};

struct Runner {
    std::string name;
    Vec3 position;
    Vec3 velocity;
    
    COLORREF suit;
    COLORREF trim;
    COLORREF gear;
    COLORREF trail;
    COLORREF hair;
    COLORREF skin;
    
    std::string role;
    std::string ability;
    
    bool grounded;
    bool dashReady;
    float dashTimer;
    float facing;
    float lastGrounded;
    float lastWall;
    float jumpBuffer;
    float landTimer;
    float vaultTimer;
    float slideTimer;
    float abilityCooldown;
    float hydroplaneTimer;
    float stamina;
    float focus;
    float airTime;
    float hitTimer;
    float heartRate = 70.0f;
    float breathingCycle = 0.0f;
    float sweatTimer = 0.0f;
    float stepTimer = 0.0f;
    int combo;
    int wallSide;
    int airJumps;

    int bodyType = BODY_ATHLETIC;
    int hairStyle = HAIR_BOB;
    int hairColor = COLOR_CRIMSON;
    int outfitStyle = OUTFIT_FULLSUIT;
    int outfitColor = COLOR_VIOLET;
    ShoesType shoesType = SHOES_SNEAKERS;

    float previewRotation = 0.0f;
    float previewBob = 0.0f;
    
    float bodyLean = 0.0f;
    float armIntensity = 0.0f;
    float impactSquash = 0.0f;
    float landingBounceFactor = 0.0f;
    float velocityBonus = 0.0f;
    int animationState = 0;  
    float weaponCooldown = 0.0f;
    bool isFiringWeapon = false;
    Vec3 weaponTarget = { 0, 0, 0 };
    int weaponRangeLevel = 0;
    int weaponCooldownLevel = 0;
    int weaponEfficiencyLevel = 0;
    float nitroStamina = 100.0f;
    bool isGrappling = false;
    Vec3 grappleAnchor = { 0, 0, 0 };
    float grappleRadius = 0.0f;
};

struct Drone {
    Vec3 anchor;
    Vec3 position;
    float angle;
    float speed;
    float radius;
    float fireTimer;
    bool isFiring;
    Vec3 laserTarget;
    bool isFiringSecondary;
    Vec3 laserTargetSecondary;
    bool isPolice;
    bool isBoss;
};

struct Citizen {
    Vec3 position;
    float bob;
    int body;
    int hair;
    int outfit;
    COLORREF hairCol;
    COLORREF outfitCol;
};

struct MovingPlatform {
    float x;
    float z;
    float width;
    float depth;
    float top;
    float startX;
    float endX;
    float startZ;
    float endZ;
    float speed;
    float timeOffset;
    COLORREF color;
    COLORREF trim;
    bool isCyber;
};

static void DrawTextShadowRaylib(const char* text, int x, int y, int size, Color color);
static void setupSafeHouses();

struct DialogueOption {
    std::string text;
    int weight;
};

struct Kite {
    Vec3 position;
    Vec3 velocity;
    float swayTime;
    std::vector<Vec3> tailSegments;
};

struct SystemAnalysis {
    float fps;
    float frameTime;
    int entityCount;
    int buildingCount;
    int particleCount;
    float memoryEstimate;
    std::string loadStatus;
    int droneCount;
};

// ============================================================================
// SYSTEM STATE
// ============================================================================
struct GameState {
    Phase phase;
    Runner naya;
    Runner sol;
    int lead;
    int tokens;
    float sync;
    float flow;
    int checkpoint;
    Vec3 checkpointNaya;
    Vec3 checkpointSol;
    float time;
    bool previousJump;
    bool previousDash;
    bool previousSwap;
    bool previousSyncLeap;
    bool previousPause;
    bool previousRestart;
    bool previousEnter;
    std::string message;
    float messageTimer;
    int flowCombo;
    DialogueLine chemistryChat;
    struct ChunkCoord { 
        int x, z; 
        bool operator==(const ChunkCoord& other) const { return x == other.x && z == other.z; }
    };
    std::vector<ChunkCoord> loadedChunks;
    float screenShake;
    int currentSeason;
    int currentLevel;
    bool levelCompleted[3][10];
    bool taskCompleted[3][10];
    int menuSelectedLevel;
    int menuSelectedSeason;
    int menuSelectedCharacter;
    int menuSelectedWeaponItem;
    int menuSelectedShopItem;
    int upgrades[2][4]; // [Naya=0, Sol=1][Speed=0, Stamina=1, Focus=2, Sync=3]
    int menuSkillSelectedStat;
    
    float weatherIntensity;
    float levelTimer;
    int laserHits;
    int syncLeapCount;
    float sumSyncVal;
    int syncValTicks;
    float sumXSpeed;
    int xSpeedTicks;
    float ghostPlaybackTime;
    float eventTimer;
    float windSpeed = 0.0f;
    float windTarget = 0.0f;
    float windDir = 1.0f;
    float windTimer = 0.0f;
    bool isFPSMode = false;
    bool openWorldMode = false;
    bool gtaMode = false;
    int wantedLevel = 0;
    int openWorldTokens = 0;
    SystemAnalysis analysis;
    Mission mission;
    int radioTrackIndex = -1;
    bool inVehicle = false;
    int vehicleIndex = -1;
    int cash = 500;
    float policeScannerTimer = 0.0f;
    Vec3 carShopPos;
    Vec3 weaponShopPos;
    int storyChapter = 0;
    int storyChoice[7];
    int storyTrust = 50;
    int storyResolve = 50;
    int storyClarity = 0;
    bool storyIntroActive = false;
    bool storyChoiceActive = false;
    bool storyCliffhangerActive = false;
    bool storyBeatTriggered[4];
    int storyBeatIndex = 0;
    int storyChoiceSelection = 0;
    float storyCinematicTimer = 0.0f;
    float storyLineTimer = 0.0f;
    float storyCaptionTimer = 0.0f;
    float storyCliffhangerTimer = 0.0f;
    std::string storySpeaker;
    std::string storyCaption;
    COLORREF storyCaptionColor = 0;
    float syncMultiplier = 1.0f;
    float syncMultiplierTimer = 0.0f;
};
static std::vector<GhostFrame> gCurrentRunFrames;

static Music gBGM;

struct CustomizationMenu {
    int selectedIndex = 0;
    float selectorLerp = 0.0f;

};

// ============================================================================
// GLOBALS
// ============================================================================
static int gWidth = 1280;
static int gHeight = 720;
static GameState gGame;
static CustomizationMenu gCustomize;
static Kite gKite; // Flying Kite Guide

static std::vector<Building> gBuildings;
static std::vector<Obstacle> gObstacles;
static std::vector<Cloud> gClouds;
static std::vector<Building> gBackdrop;
static std::vector<Token> gTokens;
static std::vector<FlyingCar> gFlyingCars;
static std::vector<StreetVehicle> gStreetVehicles;
static std::vector<StreetVehicle> gTrafficCars;
static std::vector<PoliceVehicle> gPoliceVehicles;
static std::vector<Pedestrian> gPedestrians;
static std::vector<SafeHouse> gSafeHouses;
static std::vector<Particle> gParticles;
static std::vector<Checkpoint> gCheckpoints;
static std::vector<Plane> gPlanes;
static Sun gSun;
static std::vector<Tree> gTrees;
static std::vector<RooftopDetail> gRooftopDetails;
static std::vector<Dragon> gDragons;
static std::vector<Drone> gDrones;
static std::vector<Citizen> gCitizens;
static std::vector<Bird> gBirds;
static std::vector<PowerUp> gPowerUps;
static std::vector<MovingPlatform> gMovingPlatforms;
static std::vector<EnergyDrink> gEnergyDrinks;
static std::vector<RainDrop> gRainDrops;
static std::vector<Puddle> gPuddles;
static std::vector<HackTerminal> gHackTerminals;
const float STREET_Y = -12.0f;

static GhostRun gGhostRuns[3][10]; // [Season][Level]
static float gLightningTimer = 5.0f;
static float gLightningFlash = 0.0f;
static Vec3 gLightningPos = {0,0,0};

static float gNearMissTimer = 0.0f;
static float gBoostFOV = 1.0f;
static int gLastNearMissObstacleIdx = -1;
static int gDifficulty = 1;
static int gScore = 0;

// Camera Globals
static Vec3 gCamPos = { -15.0f, 6.0f, 0.0f };
static Vec3 gCamTarget = { 10.0f, 1.5f, 0.0f };
static float gCamTilt = 0.0f;
static float gCamTiltTarget = 0.0f;
static float gCamBobY = 0.0f;
static float gCamSwayZ = 0.0f;
static float gCamSwayY = 0.0f;

// Shaders and Buffers
static Shader gCelShader;
static Shader gBloomShader;
static RenderTexture2D gScreenTarget;
static int gBuildingTextureTypeLoc = -1; // Uniform location for building texture type

static StoryChapter& currentStoryChapter() {
    return STORY_CHAPTER_DATA[gGame.storyChapter % STORY_CHAPTER_COUNT];
}

static void clearStoryRuntime() {
    gGame.storyBeatIndex = 0;
    for (int i = 0; i < 4; i++) gGame.storyBeatTriggered[i] = false;
}

// Forward declarations
static float getBeatIntensity();
static void DrawTextShadowRaylib(const char* text, int x, int y, int size, Color color);
static void setupSafeHouses();
static void drawStatusBarRaylib(int x, int y, int w, int h, float value, Color color);
static float clampf(float value, float low, float high) { return value < low ? low : (value > high ? high : value); }
static float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static float approach(float from, float to, float speed) { return from + (to - from) * speed; }
static Vec3 add(Vec3 a, Vec3 b) { return Vec3{a.x + b.x, a.y + b.y, a.z + b.z}; }
static Vec3 sub(Vec3 a, Vec3 b) { return Vec3{a.x - b.x, a.y - b.y, a.z - b.z}; }
static Vec3 mul(Vec3 a, float s) { return Vec3{a.x * s, a.y * s, a.z * s}; }
static float dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static Vec3 cross(Vec3 a, Vec3 b) { return Vec3{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
static float length(Vec3 a) { return std::sqrt(dot(a, a)); }
static Vec3 normalize(Vec3 a) {
    float len = length(a);
    if (len < 0.0001f) return Vec3{0.0f, 0.0f, 1.0f};
    return mul(a, 1.0f / len);
}
static Vec3 lerpVec(const Vec3& a, const Vec3& b, float t) {
    return Vec3{lerpf(a.x, b.x, t), lerpf(a.y, b.y, t), lerpf(a.z, b.z, t)};
}

static COLORREF rgb(int r, int g, int b) {
    return RGB((int)clampf((float)r, 0, 255), (int)clampf((float)g, 0, 255), (int)clampf((float)b, 0, 255));
}
static COLORREF shade(COLORREF color, float factor) {
    int r = (int)clampf(GetRValue(color) * factor, 0.0f, 255.0f);
    int g = (int)clampf(GetGValue(color) * factor, 0.0f, 255.0f);
    int b = (int)clampf(GetBValue(color) * factor, 0.0f, 255.0f);
    return RGB(r, g, b);
}
static COLORREF lerpColor(COLORREF a, COLORREF b, float t) {
    t = clampf(t, 0.0f, 1.0f);
    BYTE r = (BYTE)((float)GetRValue(a) + (float)(GetRValue(b) - GetRValue(a)) * t);
    BYTE g = (BYTE)((float)GetGValue(a) + (float)(GetGValue(b) - GetGValue(a)) * t);
    BYTE bl = (BYTE)((float)GetBValue(a) + (float)(GetBValue(b) - GetBValue(a)) * t);
    return RGB(r, g, bl);
}
static Color GdiToRaylibColor(COLORREF ref) {
    return Color{ GetRValue(ref), GetGValue(ref), GetBValue(ref), 255 };
}

static bool keyDown(int virtualKey) {
    return (GetAsyncKeyState(virtualKey) & 0x8000) != 0;
}

static COLORREF applyFog(COLORREF color, float depth, COLORREF skyHorizon) {
    float fogStart = 35.0f;
    float fogEnd = 240.0f;
    if (gGame.currentSeason == 1) fogEnd = 240.0f - (gGame.weatherIntensity * 185.0f);
    float t = (depth - fogStart) / (fogEnd - fogStart);
    if (t < 0.0f) return color;
    if (t > 1.0f) t = 1.0f;
    t = 1.0f - powf(1.0f - t, 1.5f);
    return lerpColor(color, skyHorizon, t);
}

static COLORREF getPresetColor(int preset) {
    switch (preset) {
        case COLOR_CRIMSON: return rgb(220, 50, 70);
        case COLOR_MINT:    return rgb(80, 255, 190);
        case COLOR_VIOLET:  return rgb(180, 100, 255);
        case COLOR_GOLD:    return rgb(255, 210, 60);
        case COLOR_NEON:    return rgb(60, 240, 255);
        case COLOR_BLACK:   return rgb(40, 40, 50);
    }
    return RGB(255, 255, 255);
}

static void triggerChemistryDialogue(const std::string& text, COLORREF color);

// ============================================================================
// WEATHER AND ATMOSPHERIC PARTICLES
// ============================================================================
struct AtmosphericParticle {
    Vector3 position;
    Vector3 velocity;
    Color color;
    float size;
    float life;
};
static const int MAX_ATMOSPHERIC_PARTICLES = 80;
static AtmosphericParticle gAtmosphericParticles[MAX_ATMOSPHERIC_PARTICLES];

static void initAtmosphericParticles() {
    for (int i = 0; i < MAX_ATMOSPHERIC_PARTICLES; i++) {
        gAtmosphericParticles[i].position = {
            (float)(rand() % 80 - 40),
            (float)(rand() % 40 + 2),
            (float)(rand() % 30 - 15)
        };
        gAtmosphericParticles[i].velocity = {
            -3.0f - (float)(rand() % 20) * 0.1f,
            -0.5f - (float)(rand() % 10) * 0.05f,
            (float)(rand() % 20 - 10) * 0.05f
        };
        COLORREF pcol = (rand() % 2 == 0) ? rgb(255, 0, 255) : rgb(255, 215, 0);
        gAtmosphericParticles[i].color = GdiToRaylibColor(pcol);
        gAtmosphericParticles[i].size = 0.04f + (float)(rand() % 4) * 0.02f;
        gAtmosphericParticles[i].life = (float)(rand() % 100) * 0.01f;
    }
}

static void updateAndRenderAtmosphericParticles(float dt, Vector3 center, Color skyColor) {
    for (int i = 0; i < MAX_ATMOSPHERIC_PARTICLES; i++) {
        gAtmosphericParticles[i].position.x += gAtmosphericParticles[i].velocity.x * dt;
        gAtmosphericParticles[i].position.y += gAtmosphericParticles[i].velocity.y * dt;
        gAtmosphericParticles[i].position.z += gAtmosphericParticles[i].velocity.z * dt;
        
        gAtmosphericParticles[i].position.z += std::sin(gGame.time * 2.0f + i) * 0.02f;
        
        if (gAtmosphericParticles[i].position.y < -10.0f || gAtmosphericParticles[i].position.x < center.x - 20.0f) {
            gAtmosphericParticles[i].position.x = center.x + 50.0f + (float)(rand() % 30);
            gAtmosphericParticles[i].position.y = center.y + 10.0f + (float)(rand() % 15);
            gAtmosphericParticles[i].position.z = center.z + (float)(rand() % 30 - 15);
            gAtmosphericParticles[i].life = 1.0f;
        }
        
        // Dynamic fog for particles
        float dist = Vector3Distance(center, gAtmosphericParticles[i].position);
        COLORREF foggedCol = applyFog(RGB(gAtmosphericParticles[i].color.r, gAtmosphericParticles[i].color.g, gAtmosphericParticles[i].color.b), dist, RGB(skyColor.r, skyColor.g, skyColor.b));
        
        DrawSphere(gAtmosphericParticles[i].position, gAtmosphericParticles[i].size, GdiToRaylibColor(foggedCol));
    }
}

// ============================================================================
// VOICE WRAPPER (STUBBED TO BYPASS SAPI SDK BUT RETAIN HUD DIALOGUE & COMBOS)
// ============================================================================
struct VoiceSystem {
    float dialogueCooldown = 0.0f;
    Sound sfxFootstep;
    Music mWind;
    void Init() {
        CoInitialize(NULL);
        InitAudioDevice();
        // Load dynamic sound resources 
        sfxFootstep = LoadSound("footstep.wav");
        mWind = LoadMusicStream("wind.wav");
        if (IsMusicReady(mWind)){
            mWind.looping = true;
            PlayMusicStream(mWind);
        }
    }
    
    void CharacterSpeak(bool isNaya, const std::string& text) {
        triggerChemistryDialogue((isNaya ? "Naya: " : "Sol: ") + text, isNaya ? RGB(255, 100, 200) : RGB(100, 255, 255));
        dialogueCooldown = 8.0f;
    }
    
    std::string PickWeighted(const std::vector<DialogueOption>& options) {
        int total = 0;
        for (const auto& o : options) total += o.weight;
        if (total <= 0) return "";
        int r = rand() % total;
        int cur = 0;
        for (const auto& o : options) {
            cur += o.weight;
            if (r < cur) return o.text;
        }
        return options.empty() ? "" : options[0].text;
    }
    
    void CharacterSpeakContextual(Runner& r, int contextType) {
        if (dialogueCooldown > 0.0f && contextType != 3) return;
        
        bool isNaya = (r.name == "Naya");
        std::vector<DialogueOption> pool;
        
        if (contextType == 1) { // Low Stamina
            if (isNaya) pool = { {"*Huff* Legs... heavy...", 10}, {"Energy failing, speed remaining!", 8}, {"Override... physical limits!", 5} };
            else pool = { {"Precision requires... more oxygen...", 10}, {"Efficiency dropping... need a breather.", 8}, {"Calculating... remaining endurance.", 5} };
        } else if (contextType == 2) { // High Flow
            if (isNaya) pool = { {"I'm the wind, Sol! Catch me!", 10}, {"This rhythm! It's perfect!", 10}, {"Nothing can stop us now!", 5} };
            else pool = { {"Synchronization at peak resonance.", 10}, {"Total clarity. Witness the line.", 10}, {"Optimal traversal patterns detected.", 5} };
        } else if (contextType == 3) { // Swap
            if (isNaya) pool = { {"Tagging in! Watch the slipstream!", 10}, {"My turn to burn! I'm taking lead!", 10}, {"Switching! Try to keep up!", 5} };
            else pool = { {"Transitioning to lead. Line calculated.", 10}, {"I've got the point. Stay close.", 10}, {"Lead position secured.", 5} };
        } else { // Generic / Praise
            if (isNaya) pool = { {"Sick landing, Sol!", 10}, {"We're breaking records today!", 10}, {"Neon pulse, duet hearts!", 5} };
            else pool = { {"Perfect execution, Naya.", 10}, {"Harmonic move. Proceed.", 10}, {"Optimal alignment.", 5} };
        }
        
        CharacterSpeak(isNaya, PickWeighted(pool));
        if (contextType == 3) dialogueCooldown = 1.5f;
    }
    
    void PlayActionSFX(const std::string& soundFile) {
        PlaySoundA(soundFile.c_str(), NULL, SND_FILENAME | SND_ASYNC | SND_NOSTOP);
    }
    
    void UpdateRecognition() {}
    void Shutdown() {
        UnloadSound(sfxFootstep);
        UnloadMusicStream(mWind);
        CloseAudioDevice();
        CoUninitialize();
    }
};

static VoiceSystem gVoice;

// ============================================================================
// LEVEL DEFINITIONS
// ============================================================================
const LevelDef LEVEL_DEFS[3][10] = {
    // Season 1
    {
        { "Cyber District", "Reach the entry of Cyber District (X >= 520)!", 520.0f, 0, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(0, 255, 255) },
        { "Cyber Token Rush", "Collect at least 4 tokens in Cyber District!", 650.0f, 4, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(255, 0, 255) },
        { "Skyline Summit", "Reach the Ultimate Duet Finish (X >= 960)!", 960.0f, 0, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(255, 255, 255) },
        { "Grid Runner", "Finish with average speed > 14m/s!", 500.0f, 0, 0.0f, 0.0f, 0.0f, false, 14.0f, 0, RGB(100, 100, 255) },
        { "Neon Alley", "Collect 5 tokens!", 450.0f, 5, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(255, 100, 255) }
    },
    // Season 2 (Locked until Season 1 completes)
    {
        { "Season 2 Dawn", "Finish the course in under 18 seconds!", 300.0f, 0, 18.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(255, 160, 60) },
        { "Token Hoarder", "Collect at least 5 neon tokens!", 400.0f, 5, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(255, 215, 0) },
        { "Flawless Flow", "Finish with combo flow at least x1.5!", 450.0f, 0, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(255, 50, 150) },
        { "Supercharger", "Maintain at least 85% Sync during the run!", 500.0f, 0, 0.0f, 85.0f, 0.0f, false, 0.0f, 0, RGB(100, 255, 255) },
        { "Stamina Preservation", "Finish with both runners above 75% stamina!", 550.0f, 0, 0.0f, 0.0f, 75.0f, false, 0.0f, 0, RGB(80, 255, 180) },
        { "Velocity Overdrive", "Finish with average X speed above 16m/s!", 600.0f, 0, 0.0f, 0.0f, 0.0f, false, 16.0f, 0, RGB(255, 255, 0) },
        { "Pinnacle Ascent", "Reach the Summit Ascent (X >= 750)!", 750.0f, 0, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(220, 220, 220) },
        { "Ultimate Laser Dodge", "Finish without getting hit by any lasers!", 800.0f, 0, 0.0f, 0.0f, 0.0f, true, 0.0f, 0, RGB(255, 80, 80) },
        { "Dragon Fire Alley", "Collect at least 6 tokens under heavy fire!", 880.0f, 6, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(255, 120, 0) },
        { "Grandmaster Duet", "Finish the complete grandmaster course!", 960.0f, 6, 45.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(0, 255, 150) }
    },
    // Season 3 (Locked until Season 2 completes)
    {
        { "Smog Factory", "Reach the central Silo (X >= 400)!", 400.0f, 0, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(80, 40, 120) },
        { "Gear Grinder", "Maintain flow x1.4 through the gears!", 550.0f, 0, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(120, 60, 40) },
        { "Midnight Transit", "Collect 6 tokens in the dark!", 700.0f, 6, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(40, 40, 100) },
        { "Neon Overflow", "Perform 3 Sync Leaps!", 850.0f, 0, 0.0f, 0.0f, 0.0f, false, 0.0f, 3, RGB(255, 0, 255) },
        { "Apex Singularity", "Reach the ultimate industrial peak!", 960.0f, 8, 40.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(200, 50, 255) },
        { "Open District", "Explore the free-roam city architecture!", 99999.0f, 0, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(100, 255, 100) }
    }
};

// ============================================================================
// SHADER SOURCE CODE
// ============================================================================
static const char* celVertexShader = 
    "#version 330\n"
    "in vec3 vertexPosition;\n"
    "in vec2 vertexTexCoord;\n"
    "in vec3 vertexNormal;\n"
    "in vec4 vertexColor;\n"
    "uniform mat4 mvp;\n"
    "uniform mat4 matModel;\n"
    "out vec3 fragPosition;\n"
    "out vec2 fragTexCoord;\n"
    "out vec3 fragNormal;\n"
    "out vec4 fragColor;\n"
    "void main() {\n"
    "    fragPosition = vec3(matModel * vec4(vertexPosition, 1.0));\n"
    "    fragTexCoord = vertexTexCoord;\n"
    "    fragNormal = normalize(vec3(matModel * vec4(vertexNormal, 0.0)));\n"
    "    fragColor = vertexColor;\n"
    "    gl_Position = mvp * vec4(vertexPosition, 1.0);\n"
    "}\n";

static const char* celFragmentShader =
    "#version 330\n"
    "in vec3 fragPosition;\n"
    "in vec2 fragTexCoord;\n"
    "in vec3 fragNormal;\n"
    "in vec4 fragColor;\n"
    "out vec4 finalColor;\n"
    "uniform vec3 lightDir;\n"
    "uniform vec3 viewPos;\n"
    "uniform float wetFactor;\n"
    "uniform int buildingTextureType;\n"
    "float rand(vec2 co){ return fract(sin(dot(co.xy ,vec2(12.9898,78.233))) * 43758.5453); }\n"
    "float brickPattern(vec2 uv, float brickWidth, float brickHeight, vec2 mortarSize) {\n"
    "    vec2 brickUV = uv / vec2(brickWidth, brickHeight);\n"
    "    if (mod(floor(brickUV.y), 2.0) < 0.5) brickUV.x += 0.5;\n"
    "    vec2 brickFrac = fract(brickUV);\n"
    "    if (brickFrac.x < mortarSize.x || brickFrac.y < mortarSize.y) return 0.0;\n"
    "    return 1.0;\n"
    "}\n"
    "float concretePattern(vec2 uv) { return rand(uv * 100.0) * 0.1 + 0.9; }\n"
    "void main() {\n"
    "    vec3 normal = normalize(fragNormal);\n"
    "    vec3 lDir = normalize(lightDir);\n"
    "    vec3 viewDir = normalize(viewPos - fragPosition);\n"
    "    float NdotL = dot(normal, lDir);\n"
    "    float intensity = NdotL * 0.5 + 0.5;\n"
    "    float band = floor(intensity * 5.0) / 5.0 + 0.15;\n"
    "    vec3 diffuse = fragColor.rgb * band;\n"
    "    vec3 halfDir = normalize(lDir + viewDir);\n"
    "    float spec = pow(max(dot(normal, halfDir), 0.0), 32.0);\n"
    "    float specIntensity = spec > 0.5 ? (0.4 + wetFactor * 0.5) : 0.0;\n"
    "    float rim = 1.0 - max(0.0, dot(viewDir, normal));\n"
    "    float rimDot = rim * max(0.0, dot(normal, lDir));\n"
    "    float rimIntensity = pow(rimDot, 5.0) > 0.12 ? 0.35 : 0.0;\n"
    "    vec3 finalDiffuseColor = diffuse;\n"
    "    vec2 worldUV = (abs(normal.y) > 0.8) ? fragPosition.xz : ((abs(normal.x) > 0.8) ? fragPosition.yz : fragPosition.xy);\n"
    "    if (buildingTextureType == 1) {\n"
    "        float brickVal = brickPattern(worldUV * 0.5, 1.5, 0.7, vec2(0.05, 0.08));\n"
    "        finalDiffuseColor *= mix(vec3(0.7), vec3(1.0), brickVal);\n"
    "    } else if (buildingTextureType == 2) {\n"
    "        finalDiffuseColor *= concretePattern(worldUV * 0.2);\n"
    "    }\n"
    "    finalColor = vec4(finalDiffuseColor + vec3(rimIntensity + specIntensity), fragColor.a);\n"
    "}\n";

static const char* bloomFragmentShader =
    "#version 330\n"
    "in vec2 fragTexCoord;\n"
    "out vec4 finalColor;\n"
    "uniform sampler2D texture0;\n"
    "uniform float bloomIntensity;\n"
    "uniform float time;\n"
    "uniform float heatHaze;\n"
    "void main() {\n"
    "    vec2 uv = fragTexCoord;\n"
    "    if (heatHaze > 0.01) {\n"
    "        uv.x += sin(uv.y * 20.0 + time * 5.0) * 0.002 * heatHaze;\n"
    "        uv.y += cos(uv.x * 20.0 + time * 5.0) * 0.002 * heatHaze;\n"
    "    }\n"
    "    float amount = 0.0012 * sin(time * 2.0);\n"
    "    vec4 rCol = texture(texture0, uv + vec2(amount, 0.0));\n"
    "    vec4 gCol = texture(texture0, uv);\n"
    "    vec4 bCol = texture(texture0, uv - vec2(amount, 0.0));\n"
    "    vec4 baseColor = vec4(rCol.r, gCol.g, bCol.b, gCol.a);\n"
    "    vec4 sum = vec4(0.0);\n"
    "    float size = 0.0028;\n"
    "    for (int i = -2; i <= 2; i++) {\n"
    "        for (int j = -2; j <= 2; j++) {\n"
    "            vec2 offset = vec2(float(i), float(j)) * size;\n"
    "            vec4 s = texture(texture0, fragTexCoord + offset);\n"
    "            float b = dot(s.rgb, vec3(0.2126, 0.7152, 0.0722));\n"
    "            if (b > 0.45) {\n"
    "                sum += s * (b - 0.45) * 2.2;\n"
    "            }\n"
    "        }\n"
    "    }\n"
    "    vec4 bloom = (sum / 25.0) * bloomIntensity;\n"
    "    vec3 col = baseColor.rgb + bloom.rgb;\n"
    "    vec2 vUv = uv - 0.5;\n"
    "    float vignette = 1.0 - dot(vUv, vUv) * 0.88;\n"
    "    col *= vignette;\n"
    "    col = pow(col, vec3(1.15));\n"
    "    finalColor = vec4(col, baseColor.a);\n"
    "}\n";

// ============================================================================
// CAMERA MANAGEMENT
// ============================================================================
static GameCamera makeCamera() {
    Runner& lead = gGame.lead == 0 ? gGame.naya : gGame.sol;

    if (gGame.inVehicle && gGame.gtaMode && gGame.vehicleIndex >= 0 && gGame.vehicleIndex < (int)gStreetVehicles.size()) {
        StreetVehicle& v = gStreetVehicles[gGame.vehicleIndex];
        float ch = cosf(v.heading), sh = sinf(v.heading);
        
        static Vec3 smoothCamPos = {0,0,0};
        float speedRatio = clampf(std::fabs(v.speed) / 45.0f, 0.0f, 1.2f);
        
        // Advanced Trailing Logic
        Vec3 targetPos = {v.position.x - ch * (12.0f + speedRatio * 5.0f), v.position.y + (5.0f + speedRatio * 2.0f), v.position.z - sh * (12.0f + speedRatio * 5.0f)};
        smoothCamPos = lerpVec(smoothCamPos, targetPos, 0.12f);

        GameCamera camera;
        camera.position = smoothCamPos;
        camera.target = Vec3{v.position.x + ch * 6.0f, v.position.y + 1.0f, v.position.z + sh * 6.0f};
        camera.forward = normalize(sub(camera.target, camera.position));
        camera.right = normalize(cross(Vec3{0.0f, 1.0f, 0.0f}, camera.forward));
        camera.up = normalize(cross(camera.forward, camera.right));
        
        float baseFocal = (float)(gHeight < gWidth ? gHeight : gWidth) * 0.75f;
        camera.focal = baseFocal * (1.0f - speedRatio * 0.22f);
        return camera;
    }

    if (gGame.isFPSMode && gGame.phase == Phase::Running) {
        float heightMult = 1.0f;
        if (lead.bodyType == BODY_TALL) heightMult = 1.2f;
        if (lead.slideTimer > 0.0f) heightMult *= 0.48f;

        float headY = 1.65f * heightMult;
        float bobY = 0.0f;
        float bobZ = 0.0f;
        float tilt = 0.0f;

        // Physical movement simulation
        if (lead.grounded && std::fabs(lead.velocity.x) > 1.0f) {
            float bobFreq = std::fabs(lead.velocity.x) * 0.85f;
            float bobAmp = 0.065f * clampf(std::fabs(lead.velocity.x) / 15.0f, 0.0f, 1.2f);
            bobY = std::abs(std::sin(gGame.time * bobFreq)) * bobAmp;
            bobZ = std::sin(gGame.time * bobFreq * 0.5f) * bobAmp * 0.5f;
            tilt = std::sin(gGame.time * bobFreq * 0.5f) * 0.02f;
        }
        
        // Landing impact compression
        if (lead.landTimer > 0.0f) {
            float landFactor = lead.landTimer / 0.22f;
            bobY -= 0.35f * landFactor * landFactor;
        }

        // Lean into turns and slides
        tilt += -lead.velocity.z * 0.018f;
        if (lead.slideTimer > 0.0f) tilt += lead.facing * 0.04f;

        Vec3 headPos = { lead.position.x, lead.position.y + headY + bobY, lead.position.z + bobZ };
        // Offset slightly forward to avoid model clipping
        headPos.x += lead.facing * 0.4f;

        GameCamera camera;
        camera.position = headPos;
        camera.target = { headPos.x + lead.facing * 20.0f, headPos.y - 0.15f, headPos.z };
        camera.forward = normalize(sub(camera.target, camera.position));

        Vec3 baseRight = normalize(cross(Vec3{0.0f, 1.0f, 0.0f}, camera.forward));
        Vec3 baseUp = normalize(cross(camera.forward, baseRight));
        float c = std::cos(tilt);
        float s = std::sin(tilt);
        camera.right = add(mul(baseRight, c), mul(baseUp, s));
        camera.up = add(mul(baseRight, -s), mul(baseUp, c));

        float baseFocal = (float)(gHeight < gWidth ? gHeight : gWidth) * 0.75f;
        float speedRatio = clampf((std::fabs(lead.velocity.x) - 16.0f) / 24.0f, 0.0f, 1.2f);
        if (lead.dashTimer > 0.0f || lead.vaultTimer > 0.0f) gBoostFOV = lerpf(gBoostFOV, 0.75f, 0.22f);
        else gBoostFOV = lerpf(gBoostFOV, 1.0f, 0.12f);
        camera.focal = baseFocal * gBoostFOV * (1.0f - speedRatio * 0.18f);

        return camera;
    }

    Vec3 targetBase = Vec3{ lead.position.x + 18.0f, lead.position.y + 1.2f, lead.position.z };
    Vec3 posBase = Vec3{ lead.position.x - 12.5f, lead.position.y + 5.0f, lead.position.z };
    
    
    if (gGame.phase == Phase::Ready) {
        float rot = gGame.time * 0.35f;
        posBase = Vec3{ lead.position.x + std::cos(rot) * 16.0f, lead.position.y + 8.5f, lead.position.z + std::sin(rot) * 16.0f };
        targetBase = Vec3{ lead.position.x, lead.position.y + 2.0f, lead.position.z };
    }
    

    if (lead.slideTimer > 0.0f) {
        posBase.y -= 1.1f;
        targetBase.y -= 0.4f;
    }

    static bool cameraInit = false;
    if (!cameraInit) {
        gCamPos = posBase;
        gCamTarget = targetBase;
        cameraInit = true;
    }

    gCamPos.x = lerpf(gCamPos.x, posBase.x, 0.12f);
    gCamPos.y = lerpf(gCamPos.y, posBase.y, 0.07f); 
    gCamPos.z = lerpf(gCamPos.z, posBase.z, 0.10f); 

    gCamTarget.x = lerpf(gCamTarget.x, targetBase.x, 0.12f);
    gCamTarget.y = lerpf(gCamTarget.y, targetBase.y, 0.07f);
    gCamTarget.z = lerpf(gCamTarget.z, targetBase.z, 0.10f);

    gCamTiltTarget = 0.0f;

    if (lead.grounded && std::fabs(lead.velocity.x) > 5.0f) {
        float bobFreq = std::fabs(lead.velocity.x) * 0.70f;
        float bobAmp = 0.04f * clampf(std::fabs(lead.velocity.x) / 17.5f, 0.0f, 1.5f);
        gCamBobY = std::abs(std::sin(gGame.time * bobFreq)) * bobAmp;
        gCamTiltTarget = std::sin(gGame.time * bobFreq * 0.5f) * 0.005f;
    } else {
        gCamBobY = lerpf(gCamBobY, 0.0f, 0.10f);
    }

    if (lead.landTimer > 0.0f) {
        float landFactor = lead.landTimer / 0.22f;
        gCamBobY -= 0.35f * landFactor * landFactor;
    }

    if (std::fabs(lead.velocity.x) > 18.0f || lead.dashTimer > 0.0f) {
        float swayFreq = 4.0f;
        float swayIntensity = clampf((std::fabs(lead.velocity.x) - 15.0f) / 15.0f, 0.0f, 1.0f);
        gCamSwayZ = std::sin(gGame.time * swayFreq) * 0.22f * swayIntensity;
        gCamSwayY = std::cos(gGame.time * swayFreq * 2.0f) * 0.10f * swayIntensity;
        gCamTiltTarget += std::sin(gGame.time * swayFreq) * 0.012f * swayIntensity;
    } else {
        gCamSwayZ = lerpf(gCamSwayZ, 0.0f, 0.10f);
        gCamSwayY = lerpf(gCamSwayY, 0.0f, 0.10f);
    }

    if (std::fabs(lead.velocity.z) > 0.1f) {
        gCamTiltTarget += -lead.velocity.z * 0.015f;
    }

    gCamTilt = lerpf(gCamTilt, gCamTiltTarget, 0.12f);

    GameCamera camera;
    camera.position = add(gCamPos, Vec3{ 0.0f, gCamBobY + gCamSwayY, gCamSwayZ });
    camera.target = gCamTarget;
    camera.forward = normalize(sub(camera.target, camera.position));

    Vec3 baseRight = normalize(cross(Vec3{0.0f, 1.0f, 0.0f}, camera.forward));
    Vec3 baseUp = normalize(cross(camera.forward, baseRight));
    float c = std::cos(gCamTilt);
    float s = std::sin(gCamTilt);
    camera.right = add(mul(baseRight, c), mul(baseUp, s));
    camera.up = add(mul(baseRight, -s), mul(baseUp, c));

    float baseFocal = (float)(gHeight < gWidth ? gHeight : gWidth) * 0.82f; 
    // Dynamic FOV based on forward velocity: stretches as the runner hits higher speeds
    float speedRatio = clampf((std::fabs(lead.velocity.x) - 16.0f) / 24.0f, 0.0f, 1.2f);
    
    if (lead.dashTimer > 0.0f || lead.vaultTimer > 0.0f) {
        gBoostFOV = lerpf(gBoostFOV, 0.65f, 0.20f); 
    } else {
        gBoostFOV = lerpf(gBoostFOV, 1.0f, 0.10f);
    }

    float finalFocal = baseFocal * gBoostFOV * (1.0f - speedRatio * 0.22f);

    if (gNearMissTimer > 0.0f) {
        float zoomFactor = std::sin((gNearMissTimer / 0.45f) * PI) * 0.28f;
        finalFocal *= (1.0f + zoomFactor);
    }

    camera.focal = finalFocal;
    return camera;
}

// ============================================================================
// GAME LOGIC & PHYSICS
// ============================================================================
static bool surfaceAt(float x, float z, SurfaceHit& hit, float margin, int* platformIdx = nullptr, int* obstacleIdx = nullptr) {
    hit.found = false; hit.top = -1000.0f; hit.minX = hit.maxX = hit.minZ = hit.maxZ = 0.0f; hit.climbable = false;
    if (platformIdx) *platformIdx = -1;
    if (obstacleIdx) *obstacleIdx = -1;

    for (size_t i = 0; i < gBuildings.size(); ++i) {
        const Building& b = gBuildings[i];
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
    const int samples = 8; bool found = false; float best = -1000.0f;
    int bestP = -1, bestO = -1;
    for (int i = 0; i <= samples; ++i) {
        float t = (float)i / (float)samples;
        float x = lerpf(previous.x, current.x, t); float z = lerpf(previous.z, current.z, t);
        SurfaceHit hit;
        int curP = -1, curO = -1;
        if (!surfaceAt(x, z, hit, 0.45f, &curP, &curO)) continue;
        if (previous.y >= hit.top - 0.15f && current.y <= hit.top + 0.24f) {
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
            top = hit.top; snapPosition = Vec3{runner.position.x + runner.facing * 1.2f, hit.top, z}; return true;
        }
    }
    return false;
}

static bool resolveSideCollision(Runner& runner, Vec3 previous) {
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
//static void drawStreetVehicle3D(const StreetVehicle& v) {
//    Vector3 pos = toRaylib(v.position);
//    Color body = GdiToRaylibColor(v.color);
//    float len = (v.carType == 1) ? 3.6f : 4.2f;
//    float wid = (v.carType == 2) ? 2.2f : 1.8f;
//    rlPushMatrix();
//    rlTranslatef(pos.x, pos.y, pos.z);
//    rlRotatef(v.heading * RAD2DEG, 0, 1, 0);
//    DrawCube(Vector3{0, 0, 0}, wid, 1.1f, len, body);
//    DrawCube(Vector3{0, 0.35f, len * 0.35f}, wid * 0.85f, 0.55f, len * 0.45f, Fade(body, 0.85f));
//    DrawCube(Vector3{0, 0.55f, -len * 0.2f}, wid * 0.75f, 0.5f, len * 0.35f, Color{80, 120, 180, 220});
//    if (v.occupied || v.speed > 0.1f) {
//        DrawSphere(Vector3{-wid*0.35f, 0.1f, len*0.5f}, 0.2f, WHITE);
//        DrawSphere(Vector3{wid*0.35f, 0.1f, len*0.5f}, 0.2f, WHITE);
//    }
//    rlPopMatrix();
//}
//
//static void drawStreet3D(const Vec3& center) {
//    int grid = 8;
//    float step = 45.0f;
//    Color asphalt = {32, 35, 40, 255};
//    Color lineCol = {210, 200, 70, 200};
//    for (int i = -grid; i <= grid; i++) {
//        for (int j = -grid; j <= grid; j++) {
//            float x = center.x + i * step;
//            float z = center.z + j * step;
//            DrawCube(Vector3{x, STREET_Y, z}, step * 0.96f, 0.12f, step * 0.96f, asphalt);
//            if (i == 0) DrawCube(Vector3{x, STREET_Y + 0.07f, z}, step * 0.04f, 0.02f, step, lineCol);
//            if (j == 0) DrawCube(Vector3{x, STREET_Y + 0.07f, z}, step, 0.02f, step * 0.04f, lineCol);
//        }
//    }
//}
//
//static void setupGTAWorld() {
//    gStreetVehicles.clear();
//    gTrafficCars.clear();
//    COLORREF colors[] = { rgb(255, 50, 50), rgb(50, 100, 255), rgb(255, 220, 50), rgb(50, 255, 100), rgb(200, 50, 255) };
//    for (int i = 0; i < 10; i++) {
//        StreetVehicle v;
//        v.position = Vec3{ (float)(rand() % 400 - 50), STREET_Y + 0.65f, (float)(rand() % 60 - 30) };
//        v.heading = (float)(rand() % 628) / 100.0f;
//        v.speed = 0.0f; v.color = colors[i % 5]; v.occupied = false; v.carType = rand() % 3;
//        gStreetVehicles.push_back(v);
//    }
//    for (int i = 0; i < 20; i++) {
//        StreetVehicle t;
//        t.position = Vec3{(float)(rand() % 800 - 100), STREET_Y + 0.65f, (float)(rand() % 80 - 40)};
//        t.heading = (rand() % 2 == 0) ? 0.0f : PI;
//        t.speed = 12.0f + (float)(rand() % 15);
//        t.color = colors[rand() % 5]; t.occupied = true; t.carType = rand() % 3;
//        gTrafficCars.push_back(t);
//    }
//    gGame.weaponShopPos = Vec3{ -40.0f, STREET_Y, -35.0f };
//    gGrappleAnchors.clear();
//    
//    if (gRadioTracks.empty()) {
//        gRadioTracks.push_back({"NEON PULSE", "radio_synth_1.mp3"});
//        gRadioTracks.push_back({"CYBER DRIVE", "radio_synth_2.mp3"});
//        gRadioTracks.push_back({"NIGHTCRAWLER", "radio_synth_3.mp3"});
//        gRadioTracks.push_back({"GLITCH CITY", "radio_synth_4.mp3"});
//    }
//}
//
//static void updateTraffic(float dt) {
//    for (auto& t : gTrafficCars) {
//        t.position.x += cosf(t.heading) * t.speed * dt;
//        t.position.z += sinf(t.heading) * t.speed * dt;
//        if (t.position.x > 800.0f) t.position.x = -200.0f;
//        if (t.position.x < -200.0f) t.position.x = 800.0f;
//    }
//}
//
//static void tryEnterExitVehicle() {
//    static bool prevF = false;
//    bool f = keyDown('F');
//    if (!f || prevF || !gGame.gtaMode) { prevF = f; return; }
//    prevF = f;
//    Runner& lead = gGame.lead == 0 ? gGame.naya : gGame.sol;
//    if (gGame.inVehicle) {
//        gStreetVehicles[gGame.vehicleIndex].occupied = false;
//        gGame.inVehicle = false;
//        if (IsMusicReady(gBGM)) StopMusicStream(gBGM);
//    } else {
//        for (size_t i = 0; i < gStreetVehicles.size(); i++) {
//            if (gStreetVehicles[i].occupied) continue;
//            float dx = lead.position.x - gStreetVehicles[i].position.x, dz = lead.position.z - gStreetVehicles[i].position.z;
//            if (dx * dx + dz * dz < 18.0f) {
//                gGame.inVehicle = true; gGame.vehicleIndex = (int)i; gStreetVehicles[i].occupied = true; return;
//            }
//        }
//    }
//}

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

static void spawnExplosion(Vec3 pos, COLORREF color) {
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
static void resetKite() {
    gKite.position = Vec3{ -4.0f, 6.0f, 0.0f };
    gKite.velocity = Vec3{ 17.5f, 0.0f, 0.0f };
    gKite.swayTime = 0.0f;
    gKite.tailSegments.clear();
    for (int i = 0; i < 8; ++i) {
        gKite.tailSegments.push_back(gKite.position);
    }
}

static void updateKite(float dt) {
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
static void saveProgression() {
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

static void loadProgression() {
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

static bool isSeasonUnlocked(int season) {
    if (season == 0) return true;
    int prevSeason = season - 1;
    for (int i = 0; i < 10; ++i) {
        if (LEVEL_DEFS[prevSeason][i].name == "") break;
        if (!gGame.taskCompleted[prevSeason][i]) return false;
    }
    return true;
}

static void resetLevelStats() {
    gGame.levelTimer = 0.0f;
    gGame.laserHits = 0;
    gGame.syncLeapCount = 0;
    gGame.sumSyncVal = 0.0f;
    gGame.syncValTicks = 0;
    gGame.sumXSpeed = 0.0f;
    gGame.xSpeedTicks = 0;
}

static void drawStreetVehicle3D(const StreetVehicle& v) {
    Vector3 pos = toRaylib(v.position);
    float beat = getBeatIntensity();
    Color body = GdiToRaylibColor(v.color);
    float len = (v.carType == 1) ? 3.6f : 4.2f;
    float wid = (v.carType == 2) ? 2.2f : 1.8f;
    float ch = cosf(v.heading), sh = sinf(v.heading);
    
    rlPushMatrix();
    rlTranslatef(pos.x, pos.y, pos.z);
    rlRotatef(v.heading * RAD2DEG, 0, 1, 0);
    rlRotatef(v.roll * RAD2DEG, 0, 0, 1);
    rlRotatef(v.pitch * RAD2DEG, 1, 0, 0);
    
    // Body
    DrawCube(Vector3{0, 0, 0}, wid, 1.1f, len, body);
    // Hood
    Vector3 hood = {0, 0.35f, len * 0.35f};
    DrawCube(hood, wid * 0.85f, 0.55f, len * 0.45f, Fade(body, 0.85f));
    // Windows
    DrawCube(Vector3{0, 0.55f, -len * 0.2f}, wid * 0.75f, 0.5f, len * 0.35f, Color{80, 120, 180, 220});
    
    // Wheels
    Color wheelCol = Color{30, 30, 35, 255};
    float wheelR = 0.45f;
    DrawCylinderEx(Vector3{-wid*0.5f, -0.2f, len*0.3f}, Vector3{-wid*0.5f-0.1f, -0.2f, len*0.3f}, wheelR, wheelR, 8, wheelCol);
    DrawCylinderEx(Vector3{wid*0.5f, -0.2f, len*0.3f}, Vector3{wid*0.5f+0.1f, -0.2f, len*0.3f}, wheelR, wheelR, 8, wheelCol);
    DrawCylinderEx(Vector3{-wid*0.5f, -0.2f, -len*0.3f}, Vector3{-wid*0.5f-0.1f, -0.2f, -len*0.3f}, wheelR, wheelR, 8, wheelCol);
    DrawCylinderEx(Vector3{wid*0.5f, -0.2f, -len*0.3f}, Vector3{wid*0.5f+0.1f, -0.2f, -len*0.3f}, wheelR, wheelR, 8, wheelCol);

    // Headlights and Underglow
    if (v.occupied || v.speed > 0.1f) {
        DrawSphere(Vector3{-wid*0.35f, 0.1f, len*0.5f}, 0.2f, WHITE);
        DrawSphere(Vector3{wid*0.35f, 0.1f, len*0.5f}, 0.2f, WHITE);
        // Neon Underglow
        Color neon = GdiToRaylibColor(shade(v.color, 2.0f));
        DrawCircle3D(Vector3{0, -0.5f, 0}, len*0.6f, Vector3{1, 0, 0}, 90.0f, Fade(neon, 0.4f + 0.2f*beat));
    }
    
    rlPopMatrix();
}

static void drawStreet3D(const Vec3& center) {
    if (!gGame.gtaMode) return;
    int grid = 8;
    float step = 45.0f;
    Color asphalt = {32, 35, 40, 255};
    Color lineCol = {210, 200, 70, 200};
    for (int i = -grid; i <= grid; i++) {
        for (int j = -grid; j <= grid; j++) {
            float x = center.x + i * step;
            float z = center.z + j * step;
            DrawCube(Vector3{x, STREET_Y, z}, step * 0.96f, 0.12f, step * 0.96f, asphalt);
            // Glowing grid lines
            if (i == 0) DrawCube(Vector3{x, STREET_Y + 0.07f, z}, step * 0.04f, 0.02f, step, lineCol);
            if (j == 0) DrawCube(Vector3{x, STREET_Y + 0.07f, z}, step, 0.02f, step * 0.04f, lineCol);
            
            // Subtle street lights at intersections
            if (i % 2 == 0 && j % 2 == 0) DrawCircle3D(Vector3{x, STREET_Y + 0.01f, z}, 5.0f, Vector3{1,0,0}, 90.0f, Fade(SKYBLUE, 0.15f));
        }
    }
}

static void setupGTAWorld() {
    gStreetVehicles.clear();
    gTrafficCars.clear();
    gPoliceVehicles.clear();
    gPedestrians.clear();
    COLORREF colors[] = { rgb(255, 50, 50), rgb(50, 100, 255), rgb(255, 220, 50), rgb(50, 255, 100), rgb(200, 50, 255) };
    
    // Parked vehicles
    for (int i = 0; i < 10; i++) {
        StreetVehicle v;
        v.position = Vec3{ (float)(rand() % 400 - 50), STREET_Y + 0.65f, (float)(rand() % 60 - 30) };
        v.heading = (float)(rand() % 628) / 100.0f;
        v.speed = 0.0f; v.speedLevel = 0; v.nitroLevel = 0; v.roll = 0; v.pitch = 0; v.drifting = false;
        v.color = colors[i % 5];
        v.occupied = false;
        v.carType = rand() % 3;
        gStreetVehicles.push_back(v);
    }
    gGame.carShopPos = Vec3{ 60.0f, STREET_Y, 25.0f };
    gGame.weaponShopPos = Vec3{ -40.0f, STREET_Y, -35.0f };
    setupSafeHouses();
    if (gRadioTracks.empty()) {
        gRadioTracks.push_back({"NEON PULSE", "radio_synth_1.mp3"});
        gRadioTracks.push_back({"CYBER DRIVE", "radio_synth_2.mp3"});
        gRadioTracks.push_back({"NIGHTCRAWLER", "radio_synth_3.mp3"});
        gRadioTracks.push_back({"GLITCH CITY", "radio_synth_4.mp3"});
    }
    // Active traffic
    for (int i = 0; i < 25; i++) {
        StreetVehicle t;
        t.position = Vec3{(float)(rand() % 800 - 100), STREET_Y + 0.65f, (float)(rand() % 80 - 40)};
        t.heading = (rand() % 2 == 0) ? 0.0f : PI;
        t.speed = 12.0f + (float)(rand() % 15); t.speedLevel = 0; t.nitroLevel = 0; t.roll = 0; t.pitch = 0; t.drifting = false;
        t.color = colors[rand() % 5];
        t.occupied = true;
        t.carType = rand() % 3;
        gTrafficCars.push_back(t);
    }
}

static void updateTraffic(float dt) {
    if (!gGame.gtaMode) return;
    for (auto& t : gTrafficCars) {
        float ch = cosf(t.heading), sh = sinf(t.heading);
        t.position.x += ch * t.speed * dt;
        t.position.z += sh * t.speed * dt;
        if (t.position.x > 800.0f) t.position.x = -200.0f;
        if (t.position.x < -200.0f) t.position.x = 800.0f;
    }
}

static void spawnPoliceVehicle() {
    if (!gGame.gtaMode || gGame.wantedLevel <= 0) return;
    if ((int)gPoliceVehicles.size() >= (gGame.wantedLevel * 2)) return;
    
    PoliceVehicle pv;
    pv.position = Vec3{(float)(rand() % 600 - 300), STREET_Y + 0.65f, (float)(rand() % 60 - 30)};
    pv.heading = (float)(rand() % 628) / 100.0f;
    pv.speed = 25.0f;
    pv.active = true;
    pv.targetIndex = gGame.lead;
    pv.searchTimer = 0.0f;
    pv.health = 100.0f;
    pv.flashTimer = 0.0f;
    gPoliceVehicles.push_back(pv);
}

static void updatePoliceVehicles(float dt) {
    if (!gGame.gtaMode || gGame.wantedLevel <= 0) return;
    
    static float spawnTimer = 0.0f;
    spawnTimer -= dt;
    if (spawnTimer < 0.0f) {
        spawnPoliceVehicle();
        spawnTimer = 3.0f - (float)gGame.wantedLevel * 0.3f;
    }
    
    Runner& target = gGame.lead == 0 ? gGame.naya : gGame.sol;
    
    for (auto it = gPoliceVehicles.begin(); it != gPoliceVehicles.end(); ) {
        PoliceVehicle& pv = *it;
        if (!pv.active) { it = gPoliceVehicles.erase(it); continue; }
        
        float dx = target.position.x - pv.position.x;
        float dz = target.position.z - pv.position.z;
        float dist = std::sqrt(dx * dx + dz * dz);
        
        if (dist < 50.0f) {
            float targetHeading = std::atan2(dz, dx);
            float headingDiff = targetHeading - pv.heading;
            while (headingDiff > PI) headingDiff -= 2 * PI;
            while (headingDiff < -PI) headingDiff += 2 * PI;
            pv.heading += headingDiff * 0.05f;
            pv.speed = 28.0f;
            pv.searchTimer = 2.0f;
        } else {
            pv.searchTimer -= dt;
            if (pv.searchTimer < 0.0f) {
                pv.speed = 10.0f;
                pv.heading += (float)(rand() % 100 - 50) * 0.01f;
            }
        }
        
        pv.flashTimer -= dt;
        float ch = cosf(pv.heading), sh = sinf(pv.heading);
        pv.position.x += ch * pv.speed * dt;
        pv.position.z += sh * pv.speed * dt;
        
        if (pv.position.x > 700.0f) pv.position.x = -300.0f;
        if (pv.position.x < -300.0f) pv.position.x = 700.0f;
        if (dist < 8.0f && pv.speed > 10.0f) {
            gGame.wantedLevel = std::min(5, gGame.wantedLevel + 1);
            gGame.message = "CAUGHT! WANTED LEVEL INCREASED!";
            gGame.messageTimer = 2.0f;
            gVoice.PlayActionSFX("alarm.wav");
            pv.flashTimer = 1.0f;
        }
        
        pv.health = std::max(0.0f, pv.health - 1.0f * dt);
        if (pv.health <= 0.0f) {
            pv.active = false;
        }
        ++it;
    }
}

static void spawnPedestrians() {
    if (!gGame.openWorldMode) return;
    if ((int)gPedestrians.size() >= 20) return;
    
    static float spawnTimer = 0.0f;
    spawnTimer -= GetFrameTime();
    if (spawnTimer < 0.0f) {
        Pedestrian ped;
        ped.position = Vec3{(float)(rand() % 500 - 250), STREET_Y + 1.2f, (float)(rand() % 40 - 20)};
        ped.heading = (float)(rand() % 628) / 100.0f;
        ped.speed = 2.0f + (float)(rand() % 3);
        ped.bodyType = rand() % 4;
        ped.outfitType = rand() % 4;
        ped.outfitColor = rgb(rand() % 256, rand() % 256, rand() % 256);
        ped.bob = (float)(rand() % 100);
        gPedestrians.push_back(ped);
        spawnTimer = 2.5f;
    }
}

static void updatePedestrians(float dt) {
    for (auto it = gPedestrians.begin(); it != gPedestrians.end(); ) {
        Pedestrian& ped = *it;
        float ch = cosf(ped.heading), sh = sinf(ped.heading);
        ped.position.x += ch * ped.speed * dt;
        ped.position.z += sh * ped.speed * dt;
        ped.bob += 3.0f * dt;
        
        if (ped.position.x > 400.0f || ped.position.x < -400.0f || 
            ped.position.z > 60.0f || ped.position.z < -60.0f) {
            it = gPedestrians.erase(it);
        } else {
            ++it;
        }
    }
}

static void setupSafeHouses() {
    gSafeHouses.clear();
    gSafeHouses.push_back(SafeHouse{Vec3{50.0f, STREET_Y, -40.0f}, "Downtown Safe House", true});
    gSafeHouses.push_back(SafeHouse{Vec3{200.0f, STREET_Y, 35.0f}, "East Side Hideout", true});
    gSafeHouses.push_back(SafeHouse{Vec3{400.0f, STREET_Y, -25.0f}, "North District Base", true});
}

static void updateSafeHouseInteraction() {
    if (!gGame.gtaMode || gGame.wantedLevel <= 0) return;
    
    Runner& lead = gGame.lead == 0 ? gGame.naya : gGame.sol;
    for (const auto& sh : gSafeHouses) {
        float dist = length(sub(lead.position, sh.position));
        if (dist < 15.0f) {
            gGame.message = "IN SAFE HOUSE - WANTED LEVEL RESET";
            gGame.messageTimer = 0.1f;
            if (keyDown('E')) {
                gGame.wantedLevel = 0;
                gGame.openWorldTokens = 0;
                gGame.message = "SAFE! WANTED LEVEL CLEARED.";
                gGame.messageTimer = 2.0f;
                gVoice.PlayActionSFX("win.wav");
            }
            return;
        }
    }
}

static const COLORREF SHOP_COLORS[] = {
    RGB(255, 50, 50), RGB(50, 100, 255), RGB(255, 220, 50), 
    RGB(50, 255, 100), RGB(200, 50, 255), RGB(255, 255, 255), RGB(30, 30, 30)
};

static void updateCarShopMenu(float dt) {
    static bool pUp = false, pDown = false, pEnter = false, pEsc = false, pLeft = false, pRight = false;
    bool up = keyDown(VK_UP) || keyDown('W');
    bool down = keyDown(VK_DOWN) || keyDown('S');
    bool left = keyDown(VK_LEFT) || keyDown('A');
    bool right = keyDown(VK_RIGHT) || keyDown('D');
    bool enter = keyDown(VK_RETURN);
    bool esc = keyDown(VK_ESCAPE);

    if (gGame.vehicleIndex < 0) { gGame.phase = Phase::Running; return; }
    StreetVehicle& v = gStreetVehicles[gGame.vehicleIndex];

    if (up && !pUp) gGame.menuSelectedShopItem = (gGame.menuSelectedShopItem + 2) % 3;
    if (down && !pDown) gGame.menuSelectedShopItem = (gGame.menuSelectedShopItem + 1) % 3;

    if (gGame.menuSelectedShopItem == 0) {
        static int colorIdx = 0;
        if ((left && !pLeft) || (right && !pRight)) {
            colorIdx = left ? (colorIdx + 6) % 7 : (colorIdx + 1) % 7;
            if (gGame.cash >= 200) {
                v.color = SHOP_COLORS[colorIdx];
                gGame.cash -= 200;
                gVoice.PlayActionSFX("buy.wav");
            }
        }
    }

    if (enter && !pEnter) {
        if (gGame.menuSelectedShopItem == 1 && v.speedLevel < 5) {
            int cost = (v.speedLevel + 1) * 800;
            if (gGame.cash >= cost) {
                gGame.cash -= cost;
                v.speedLevel++;
                gVoice.PlayActionSFX("upgrade.wav");
            }
        } else if (gGame.menuSelectedShopItem == 2 && v.nitroLevel < 5) {
            int cost = (v.nitroLevel + 1) * 600;
            if (gGame.cash >= cost) {
                gGame.cash -= cost;
                v.nitroLevel++;
                gVoice.PlayActionSFX("upgrade.wav");
            }
        }
    }

    if (esc && !pEsc) gGame.phase = Phase::Running;

    pUp = up; pDown = down; pEnter = enter; pEsc = esc; pLeft = left; pRight = right;
}

static void drawCarShop2D() {
    DrawRectangle(0, 0, gWidth, gHeight, Color{10, 15, 25, 240});
    DrawTextShadowRaylib("CYBER TUNING GARAGE", 50, 40, 36, LIME);
    
    char cashTxt[64];
    sprintf(cashTxt, "CASH: $%d", gGame.cash);
    DrawTextShadowRaylib(cashTxt, 50, 90, 24, GOLD);

    if (gGame.vehicleIndex < 0) return;
    StreetVehicle& v = gStreetVehicles[gGame.vehicleIndex];
    const char* options[] = { "EXTERIOR RESPRAY ($200)", "ENGINE PERFORMANCE", "NITRO COMPRESSION" };
    
    for (int i = 0; i < 3; i++) {
        int y = 180 + i * 130;
        bool sel = (gGame.menuSelectedShopItem == i);
        if (sel) {
            DrawRectangle(40, y - 15, 600, 110, Color{40, 60, 40, 200});
            DrawRectangleLines(40, y - 15, 600, 110, LIME);
        }
        DrawText(options[i], 60, y, 22, sel ? WHITE : GRAY);
        
        if (i == 1 || i == 2) {
            int level = (i == 1) ? v.speedLevel : v.nitroLevel;
            for (int j = 0; j < 5; j++) {
                DrawRectangle(60 + j * 45, y + 45, 38, 15, j < level ? LIME : Color{30, 35, 40, 255});
                DrawRectangleLines(60 + j * 45, y + 45, 38, 15, GRAY);
            }
            if (level < 5) {
                char costTxt[32];
                int cost = (level + 1) * (i == 1 ? 800 : 600);
                sprintf(costTxt, "UPGRADE: $%d", cost);
                DrawText(costTxt, 300, y + 45, 18, gGame.cash >= cost ? GOLD : RED);
            } else {
                DrawText("MAX PERFORMANCE REACHED", 300, y + 45, 18, SKYBLUE);
            }
        } else if (i == 0) {
             DrawText("Use A/D or Arrow Keys to cycle colors", 60, y + 45, 16, GRAY);
             DrawRectangle(400, y + 40, 60, 30, GdiToRaylibColor(v.color));
             DrawRectangleLines(400, y + 40, 60, 30, WHITE);
        }
    }
    
    DrawTextShadowRaylib("W/S: Navigate  A/D: Change Color  ENTER: Upgrade  ESC: Leave Garage", 50, gHeight - 60, 20, GRAY);
}

static void updateMissionSystem(float dt) {
    if (!gGame.openWorldMode || gGame.phase != Phase::Running) return;

    Runner& lead = gGame.lead == 0 ? gGame.naya : gGame.sol;
    Vec3 pPos = lead.position;

    // Generator
    if (!gGame.mission.active) {
        static float missionRetryTimer = 5.0f;
        missionRetryTimer -= dt;
        if (missionRetryTimer <= 0.0f) {
            missionRetryTimer = 30.0f + (float)(rand() % 30);
            
            int roll = rand() % 2;
            if (roll == 0 && !gStreetVehicles.empty()) {
                // Car Delivery
                int vIdx = rand() % gStreetVehicles.size();
                if (!gStreetVehicles[vIdx].occupied) {
                    gGame.mission.type = MissionType::Delivery;
                    gGame.mission.active = true;
                    gGame.mission.targetIndex = vIdx;
                    gGame.mission.targetPos = Vec3{ (float)(rand() % 600 - 100), STREET_Y + 0.1f, (float)(rand() % 100 - 50) };
                    gGame.mission.timer = 150.0f;
                    gGame.mission.reward = 2500;
                    gGame.message = "JOB: STEAL THE MARKED CAR AND DELIVER IT";
                    gGame.messageTimer = 4.0f;
                }
            } else if (!gHackTerminals.empty()) {
                // Drone Hacking
                int hIdx = rand() % gHackTerminals.size();
                if (!gHackTerminals[hIdx].used) {
                    gGame.mission.type = MissionType::Hacking;
                    gGame.mission.active = true;
                    gGame.mission.targetIndex = hIdx;
                    gGame.mission.targetPos = gHackTerminals[hIdx].position;
                    gGame.mission.timer = 180.0f;
                    gGame.mission.reward = 3500;
                    gGame.mission.progress = 0.0f;
                    gGame.message = "JOB: INFILTRATE TERMINAL AND OVERRIDE";
                    gGame.messageTimer = 4.0f;
                }
            }
        }
    }

    // Active Logic
    if (gGame.mission.active) {
        gGame.mission.timer -= dt;
        if (gGame.mission.timer <= 0.0f) {
            gGame.mission.active = false;
            gGame.message = "CONTRACT EXPIRED: MISSION FAILED";
            gGame.messageTimer = 2.5f;
        }

        if (gGame.mission.type == MissionType::Delivery) {
            StreetVehicle& v = gStreetVehicles[gGame.mission.targetIndex];
            float distToGoal = length(sub(v.position, gGame.mission.targetPos));
            if (distToGoal < 15.0f && gGame.inVehicle && gGame.vehicleIndex == gGame.mission.targetIndex) {
                gGame.mission.active = false;
                gGame.cash += gGame.mission.reward;
                gGame.message = "VEHICLE DELIVERED: +$2500";
                gGame.messageTimer = 3.5f;
                gVoice.PlayActionSFX("win.wav");
                gStreetVehicles[gGame.vehicleIndex].occupied = false;
                gGame.inVehicle = false;
                gGame.vehicleIndex = -1;
            }
        } else if (gGame.mission.type == MissionType::Hacking) {
            float distToTerm = length(sub(pPos, gGame.mission.targetPos));
            if (distToTerm < 8.0f) {
                float oldProg = gGame.mission.progress;
                gGame.mission.progress += dt * 12.0f;
                
                // Security Response
                if ((int)oldProg / 25 != (int)gGame.mission.progress / 25) {
                    spawnDrone(pPos.x + 60.0f, pPos.z + (rand() % 30 - 15), 0, 18.0f, true);
                    gGame.wantedLevel = std::min(5, gGame.wantedLevel + 1);
                }

                if (gGame.mission.progress >= 100.0f) {
                    gGame.mission.active = false;
                    gGame.cash += gGame.mission.reward;
                    gGame.message = "SYSTEMS COMPROMISED: +$3500";
                    gGame.messageTimer = 3.5f;
                    gVoice.PlayActionSFX("hack.wav");
                    gHackTerminals[gGame.mission.targetIndex].used = true;
                    gGame.wantedLevel = std::max(0, gGame.wantedLevel - 2);
                }
            }
        }
    }
}

static void drawMissionObjective3D() {
    if (!gGame.mission.active) return;
    
    Vector3 pos = toRaylib(gGame.mission.targetPos);
    float beat = getBeatIntensity();
    float pulse = sinf(GetTime() * 6.0f) * 0.5f + 0.5f;
    Color col = (gGame.mission.type == MissionType::Delivery) ? LIME : GOLD;
    
    // Delivery/Goal Pillar
    DrawCylinderEx(Vector3{pos.x, pos.y + 12.0f + pulse, pos.z}, Vector3{pos.x, pos.y + 1.0f, pos.z}, 0.6f, 0.05f, 12, col);
    DrawCircle3D(Vector3{pos.x, pos.y + 0.15f, pos.z}, 6.0f, Vector3{1,0,0}, 90.0f, Fade(col, 0.2f + 0.2f * beat));

    if (gGame.mission.type == MissionType::Delivery) {
        StreetVehicle& targetV = gStreetVehicles[gGame.mission.targetIndex];
        if (!gGame.inVehicle || gGame.vehicleIndex != gGame.mission.targetIndex) {
            Vector3 vPos = toRaylib(targetV.position);
            DrawCylinderEx(Vector3{vPos.x, vPos.y + 6.0f, vPos.z}, Vector3{vPos.x, vPos.y + 1.5f, vPos.z}, 0.2f, 0.4f, 6, GREEN);
            DrawSphere(Vector3{vPos.x, vPos.y + 6.5f + pulse * 0.5f, vPos.z}, 0.5f, GREEN);
        }
    }
}

static void updateVehicleDriving(float dt) {
    if (!gGame.inVehicle || gGame.vehicleIndex < 0 || gGame.vehicleIndex >= (int)gStreetVehicles.size()) return;
    StreetVehicle& v = gStreetVehicles[gGame.vehicleIndex];

    // Radio Logic
    static bool prevR = false;
    bool rKey = keyDown('R');
    if (rKey && !prevR) {
        gGame.radioTrackIndex++;
        if (gGame.radioTrackIndex >= (int)gRadioTracks.size()) gGame.radioTrackIndex = -1;

        if (gGame.radioTrackIndex == -1) {
            if (IsMusicReady(gBGM)) StopMusicStream(gBGM);
            gGame.message = "RADIO: OFF";
            gGame.messageTimer = 1.0f;
        } else {
            if (IsMusicReady(gBGM)) {
                StopMusicStream(gBGM);
                UnloadMusicStream(gBGM);
            }
            gBGM = LoadMusicStream(gRadioTracks[gGame.radioTrackIndex].fileName.c_str());
            if (IsMusicReady(gBGM)) {
                gBGM.looping = true;
                PlayMusicStream(gBGM);
                gGame.message = "RADIO: " + gRadioTracks[gGame.radioTrackIndex].name;
                gGame.messageTimer = 2.0f;
            }
        }
    }
    prevR = rKey;

    Runner& lead = gGame.lead == 0 ? gGame.naya : gGame.sol;

    // Advanced Input Processing
    float accelIn = (keyDown('W') ? 1.0f : (keyDown('S') ? -0.8f : 0.0f));
    float steerIn = (keyDown('A') ? 1.0f : (keyDown('D') ? -1.0f : 0.0f));
    bool drifting = keyDown(VK_SPACE) && std::fabs(v.speed) > 10.0f;

    // Framework upgrades: Body roll and pitch simulation
    float targetRoll = steerIn * -0.12f * clampf(v.speed / 25.0f, 0.0f, 1.0f);
    float targetPitch = accelIn * 0.06f;
    v.roll = approach(v.roll, targetRoll, dt * 6.0f);
    v.pitch = approach(v.pitch, targetPitch, dt * 6.0f);

    float speedMult = 1.0f + (float)v.speedLevel * 0.20f;
    float nitroMult = 1.0f + (float)v.nitroLevel * 0.35f;

    bool nitro = keyDown(VK_SHIFT) && lead.nitroStamina > 5.0f;
    float power = (nitro ? 70.0f : 38.0f) * speedMult;
    float topSpd = (nitro ? 75.0f : 45.0f) * speedMult;

    if (nitro) {
        lead.nitroStamina -= dt * (30.0f / nitroMult);
        if ((int)(gGame.time * 60) % 4 == 0) spawnExplosion(add(v.position, Vec3{0, 0, -1.2f}), v.color);
    } else lead.nitroStamina = std::min(100.0f, lead.nitroStamina + dt * 12.0f);

    v.speed += accelIn * power * dt;
    if (std::fabs(accelIn) < 0.1f) v.speed = approach(v.speed, 0.0f, dt * 20.0f);
    v.speed = clampf(v.speed, -15.0f, topSpd);

    // Advanced Steering: Drift framework
    float turnSpeed = drifting ? 4.2f : (nitro ? 1.4f : 2.6f);
    if (std::fabs(v.speed) > 1.5f) {
        float dir = (v.speed >= 0.0f ? 1.0f : -1.0f);
        v.heading += steerIn * turnSpeed * dt * dir;
    }

    float ch = cosf(v.heading), sh = sinf(v.heading);
    v.position.x += ch * v.speed * dt;
    v.position.z += sh * v.speed * dt;
    v.position.y = STREET_Y + 0.65f;


    // Car Shop Entry Check
    if (length(sub(v.position, gGame.carShopPos)) < 12.0f && std::fabs(v.speed) < 1.0f) {
        gGame.message = "PRESS 'H' TO ENTER TUNING SHOP";
        gGame.messageTimer = 0.1f;
        if (keyDown('H')) {
            gGame.phase = Phase::CarShop;
            gGame.menuSelectedShopItem = 0;
            v.speed = 0.0f;
        }
    }

    Runner& follower = gGame.lead == 0 ? gGame.sol : gGame.naya;
    lead.position = v.position;
    lead.velocity = Vec3{ch * v.speed, 0.0f, sh * v.speed};
    follower.position = add(lead.position, Vec3{0.0f, 0.0f, 2.5f});
    follower.velocity = lead.velocity;

    for (const auto& t : gTrafficCars) {
        float dx = v.position.x - t.position.x, dz = v.position.z - t.position.z;
        if (dx * dx + dz * dz < 10.0f && std::fabs(v.speed) > 6.0f) {
            gGame.openWorldTokens += 2;
            gGame.wantedLevel = std::min(5, gGame.openWorldTokens / 3);
            gGame.cash += 50;
            gGame.message = "HIT AND RUN!";
            gGame.messageTimer = 1.5f;
            gVoice.PlayActionSFX("alarm.wav");
            break;
        }
    }
}

static void tryEnterExitVehicle() {
    static bool prevF = false;
    bool f = keyDown('F');
    if (!f || prevF || gGame.phase != Phase::Running || !gGame.gtaMode) { prevF = f; return; }
    prevF = f;
    Runner& lead = gGame.lead == 0 ? gGame.naya : gGame.sol;
    if (gGame.inVehicle) {
        gStreetVehicles[gGame.vehicleIndex].occupied = false;
        gStreetVehicles[gGame.vehicleIndex].speed = 0.0f;
        gGame.inVehicle = false;
        gGame.vehicleIndex = -1;
        lead.position.y = STREET_Y + 1.2f;
        gGame.message = "EXITED VEHICLE";
        gGame.messageTimer = 1.5f;
    } else {
        for (size_t i = 0; i < gStreetVehicles.size(); i++) {
            if (gStreetVehicles[i].occupied) continue;
            float dx = lead.position.x - gStreetVehicles[i].position.x;
            float dz = lead.position.z - gStreetVehicles[i].position.z;
            if (dx * dx + dz * dz < 18.0f) {
                gGame.inVehicle = true;
                gGame.vehicleIndex = (int)i;
                gStreetVehicles[i].occupied = true;
                gGame.message = "WASD TO DRIVE | F TO EXIT";
                gGame.messageTimer = 2.5f;
                return;
            }
        }
        gGame.message = "NO VEHICLE NEARBY";
        gGame.messageTimer = 1.0f;
    }
}

static void setupCourse() {
    gBuildings.clear(); gObstacles.clear(); gClouds.clear(); gBackdrop.clear(); gTokens.clear(); gCheckpoints.clear(); gTrees.clear(); gRooftopDetails.clear(); gDragons.clear();
    gPlanes.clear(); gFlyingCars.clear(); gBirds.clear(); gPowerUps.clear(); gEnergyDrinks.clear(); gDrones.clear(); gCitizens.clear();
    gMovingPlatforms.clear(); gPuddles.clear();
    gHackTerminals.clear();
    gStreetVehicles.clear(); gTrafficCars.clear();
    
    gSun.position = Vec3{50.0f, 45.0f, -12.0f}; gSun.radius = 8.5f; gSun.intensity = 1.0f;

    float finishX = LEVEL_DEFS[gGame.currentSeason][gGame.currentLevel].finishX;
    COLORREF theme = LEVEL_DEFS[gGame.currentSeason][gGame.currentLevel].themeColor;

    gGame.loadedChunks.clear();
    gGame.openWorldMode = (LEVEL_DEFS[gGame.currentSeason][gGame.currentLevel].name == "Open District");
    gGame.gtaMode = gGame.openWorldMode;
    
    // STARTING HUB (Guaranteed safe start)
    gBuildings.push_back(Building{0.0f, 0.0f, 40.0f, 18.0f, 0.0f, rgb(43, 61, 78), theme, 0});

    std::vector<Building> proceduralBuildings;
    float cursorX = 45.0f;
    while (cursorX < finishX + 60.0f) {
        float bWidth = 18.0f + (float)(rand() % 22);
        float bDepth = 14.0f + (float)(rand() % 8);
        float bHeight = -2.0f + (float)(rand() % 12);
        
        // Difficulty scaling based on distance
        if (cursorX > 400.0f) bHeight += (float)(rand() % 15);
        if (gGame.currentSeason == 2) bHeight += 10.0f; // Industrial Silos

        COLORREF bCol = rgb(30 + rand()%30, 40 + rand()%30, 50 + rand()%40);
        int tex = rand() % 3;
        
        gBuildings.push_back(Building{cursorX, (float)(rand()%10-5), bWidth, bDepth, bHeight, bCol, theme, tex});

        // Auto-Develop Obstacles based on building data
        if (rand() % 100 < 45) {
            float ox = cursorX + (float)(rand()%(int)bWidth - bWidth*0.5f)*0.6f;
            addObstacleOnSurface(ox, (float)(rand()%6-3), 2.5f, 2.5f, 1.2f, shade(bCol, 0.7f), theme, true, "vent");
        }
        
        cursorX += bWidth + 6.0f + (float)(rand() % 12);
    }

    for (const auto& b : gBuildings) {
            // Generate puddles for Season 1 (Rainy)
            if (gGame.currentSeason == 1 && rand() % 100 < 38 && b.x > 30.0f) {
                gPuddles.push_back(Puddle{{b.x + (float)(rand()%10-5), b.top + 0.02f, b.z + (float)(rand()%8-4)}, 2.2f + (float)(rand()%4)});
            }
            
            // Procedural Rooftop Detail Objects
            if (b.width > 15.0f && rand() % 100 < 60) {
                int count = 1 + rand() % 2;
                for (int d = 0; d < count; d++) {
                    float dx = b.x + (float)(rand() % (int)b.width - b.width*0.5f) * 0.8f;
                    float dz = b.z + (float)(rand() % (int)b.depth - b.depth*0.5f) * 0.8f;
                    gRooftopDetails.push_back(RooftopDetail{Vec3{dx, b.top, dz}, rand() % 4, (float)(rand() % 360)});
                }
            }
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

    auto addJumpPad = [](float x, float z, float width, float depth) {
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

    if (gGame.openWorldMode) setupGTAWorld();
}

static Runner makeRunner(const std::string& name, const std::string& role, const std::string& ability, float x, float y, float z, COLORREF suit, COLORREF trim, COLORREF gear, COLORREF trail, COLORREF hair, COLORREF skin) {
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
    
    if (name == "Naya") {
        runner.bodyType = BODY_ATHLETIC;
        runner.hairStyle = HAIR_BOB;
        runner.hairColor = COLOR_CRIMSON;
        runner.outfitStyle = OUTFIT_FULLSUIT;
        runner.outfitColor = COLOR_VIOLET;
    }
    return runner;
}

static void resetGame() {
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
        gGame.storyTrust = 50;
        gGame.storyResolve = 50;
        gGame.storyClarity = 0;
        for (int i = 0; i < STORY_CHAPTER_COUNT; ++i) gGame.storyChoice[i] = -1;
        firstLoad = false;
    }

    gGame.storyChapter = storyChapterForLevel(gGame.currentSeason, gGame.currentLevel);
    setupCourse();
    resetKite();
    gParticles.clear();
    gGame.phase = Phase::Ready;
    gGame.naya = makeRunner("Naya", "speed runner", "Vault Boost", -8.0f, 1.0f, -1.6f, rgb(255, 95, 136), rgb(255, 200, 90), rgb(42, 26, 48), rgb(255, 149, 89), rgb(28, 21, 32), rgb(189, 127, 97));
    gGame.sol = makeRunner("Sol", "precision runner", "Anchor Step", -12.2f, 1.0f, 1.9f, rgb(36, 210, 194), rgb(117, 217, 255), rgb(20, 58, 64), rgb(105, 237, 255), rgb(74, 43, 26), rgb(143, 95, 75));
    if (gGame.openWorldMode) {
        gGame.naya.position = Vec3{12.0f, STREET_Y + 1.2f, -2.0f};
        gGame.sol.position = Vec3{12.0f, STREET_Y + 1.2f, 2.0f};
    }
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
    gGame.wantedLevel = 0;
    gGame.openWorldTokens = 0;
    gGame.policeScannerTimer = 5.0f;
    gGame.inVehicle = false;
    gGame.vehicleIndex = -1;
    if (gGame.gtaMode) gGame.cash = 500;
    clearStoryRuntime();

    if (gGame.openWorldMode) {
        gGame.message = "OPEN DISTRICT - F: enter cars | WASD drive | tokens raise wanted level";
    } else if (isStoryMission(gGame.currentSeason, gGame.currentLevel)) {
        gGame.message = "CHAPTER " + std::to_string(gGame.storyChapter + 1) + ": " + currentStoryChapter().title;
    } else {
        gGame.message = "MISSION " + std::to_string(gGame.currentLevel + 1) + ": " + LEVEL_DEFS[gGame.currentSeason][gGame.currentLevel].name;
    }
    gGame.messageTimer = 5.0f; gGame.flowCombo = 0; gScore = 0;


    resetLevelStats();
    if (!isStoryMission(gGame.currentSeason, gGame.currentLevel)) {
        triggerChemistryDialogue("Naya: Ready to break some records?", RGB(255, 100, 200));
    }
    gCurrentRunFrames.clear(); // Clear frames for current run
}

// ============================================================================
// GAMEPLAY UPDATES
// ============================================================================
static void updateRunnerMovement(Runner& runner, float dt, bool isLead, float moveXInput, float moveZInput, bool jumpPressed, bool dashPressed, bool slidePressed, bool grapplePressed) {
    Vec3 previous = runner.position;

    // Grapple Hook logic
    if (grapplePressed && !runner.isGrappling && !runner.grounded) {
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
        if (!grapplePressed || jumpPressed || runner.grounded) {
            runner.isGrappling = false;
            if (jumpPressed) {
                runner.velocity.y = 16.0f;
                runner.velocity.x += runner.facing * 8.0f;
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
            return; 
        }
    }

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
            gGame.syncMultiplier = std::min(5.0f, gGame.syncMultiplier + 0.25f);
            gGame.syncMultiplierTimer = 4.0f;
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

static void updateDualRunnerSystem(float dt) {
    auto updateWeaponLogic = [&](Runner& r, bool firePressed) {
        r.weaponCooldown -= dt;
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
                gGame.message = "HAZARD TRIGGERED!";
                gGame.messageTimer = 1.0f;
            } else if (targetIdx != -1) {
                r.isFiringWeapon = true;
                r.weaponTarget = gDrones[targetIdx].position;
                r.weaponCooldown = cdBase;
                r.stamina -= stamCost;
                spawnExplosion(gDrones[targetIdx].position, r.trail);
                gDrones.erase(gDrones.begin() + targetIdx);
                gVoice.PlayActionSFX("laser.wav");
                gScore += (int)(250 * gGame.syncMultiplier);
                gGame.message = "NEURAL PULSE: DRONE NEUTRALIZED";
                gGame.messageTimer = 1.0f;
            }
        }
    };

    if (gGame.inVehicle && gGame.gtaMode) {
        updateWeaponLogic(gGame.naya, keyDown('X'));
        updateWeaponLogic(gGame.sol, keyDown('M'));
        updateVehicleDriving(dt);
        return;
    }

    if (gGame.gtaMode && !gGame.inVehicle) {
        float dNaya = length(sub(gGame.naya.position, gGame.weaponShopPos)), dSol = length(sub(gGame.sol.position, gGame.weaponShopPos));
        if (dNaya < 8.0f || dSol < 8.0f) {
            gGame.message = "PRESS 'H' TO ENTER WEAPON ARMORY"; gGame.messageTimer = 0.1f;
            if (keyDown('H')) { gGame.phase = Phase::WeaponShop; gGame.menuSelectedWeaponItem = 0; }
        }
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
    bool nayaGrapplePressed = keyDown('V');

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
    bool solGrapplePressed = keyDown('B');

    updateWeaponLogic(gGame.naya, nayaFirePressed);
    updateWeaponLogic(gGame.sol, solFirePressed);

    updateRunnerMovement(gGame.naya, dt, gGame.lead == 0, nayaMoveXInput, nayaMoveZInput, nayaJumpPressed, nayaDashPressed, nayaSlidePressed, nayaGrapplePressed);
    updateRunnerMovement(gGame.sol, dt, gGame.lead == 1, solMoveXInput, solMoveZInput, solJumpPressed, solDashPressed, solSlidePressed, solGrapplePressed);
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

    gGame.syncMultiplierTimer = std::max(0.0f, gGame.syncMultiplierTimer - dt);
    if (gGame.syncMultiplierTimer <= 0.0f) {
        gGame.syncMultiplier = approach(gGame.syncMultiplier, 1.0f, dt * 0.5f);
    }

    gGame.screenShake = lerpf(gGame.screenShake, 0.0f, dt * 5.0f);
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

static void triggerChemistryDialogue(const std::string& text, COLORREF color) {
    gGame.chemistryChat.text = text;
    gGame.chemistryChat.timer = 2.5f;
    gGame.chemistryChat.color = color;
}

static void updateCustomizationMenu(float dt) {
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

static void updateStoryChoice(float dt) {
    if (!gGame.storyChoiceActive) return;

    static bool pUp = false, pDown = false, pEnter = false;
    bool up = keyDown(VK_UP) || keyDown('W') || keyDown(VK_LEFT) || keyDown('A');
    bool down = keyDown(VK_DOWN) || keyDown('S') || keyDown(VK_RIGHT) || keyDown('D');
    bool enter = keyDown(VK_RETURN);

    if (up && !pUp) { gGame.storyChoiceSelection = 0; gVoice.PlayActionSFX("select.wav"); }
    if (down && !pDown) { gGame.storyChoiceSelection = 1; gVoice.PlayActionSFX("select.wav"); }

    if (enter && !pEnter) {
        int choice = gGame.storyChoiceSelection;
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
        gVoice.PlayActionSFX("upgrade.wav");
    }

    pUp = up; pDown = down; pEnter = enter;
}

static void drawStoryChoice2D() {
    if (!gGame.storyChoiceActive) return;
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
                gParticles.push_back(p);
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

    // Police Scanner Chatter: Periodic audio cues that increase in frequency with Wanted Level
    if (gGame.wantedLevel >= 1) {
        gGame.policeScannerTimer -= GetFrameTime();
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
    gGame.analysis.fps = 1.0f / GetFrameTime();
    gGame.analysis.frameTime = GetFrameTime() * 1000.0f;
    gGame.analysis.buildingCount = (int)gBuildings.size() + (int)gBackdrop.size();
    gGame.analysis.droneCount = (int)gDrones.size();
    gGame.analysis.particleCount = (int)gParticles.size() + (int)gRainDrops.size();
    gGame.analysis.entityCount = gGame.analysis.buildingCount + gGame.analysis.droneCount + (int)gCitizens.size();
    
    if (gGame.analysis.fps > 55) gGame.analysis.loadStatus = "OPTIMAL";
    else if (gGame.analysis.fps > 30) gGame.analysis.loadStatus = "NOMINAL";
    else gGame.analysis.loadStatus = "STRESSED";
}

static void updateGame(float dt) {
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

    if (gGame.storyChoiceActive) {
        updateStoryChoice(dt);
        return;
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

    if (IsMusicReady(gBGM)) UpdateMusicStream(gBGM);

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

    // Update story beats
    if (gGame.phase == Phase::Running && isStoryMission(gGame.currentSeason, gGame.currentLevel)) {
        StoryChapter& chap = currentStoryChapter();
        float leadX = (gGame.lead == 0 ? gGame.naya.position.x : gGame.sol.position.x);
        float finishX = LEVEL_DEFS[gGame.currentSeason][gGame.currentLevel].finishX;
        float triggers[] = { finishX * 0.15f, finishX * 0.45f, finishX * 0.75f };
        
        if (gGame.storyBeatIndex < (int)chap.beats.size()) {
            if (leadX >= triggers[gGame.storyBeatIndex] && !gGame.storyBeatTriggered[gGame.storyBeatIndex]) {
                const CinematicLine& beat = chap.beats[gGame.storyBeatIndex];
                triggerChemistryDialogue(beat.speaker + ": " + beat.text, beat.color);
                gGame.storyBeatTriggered[gGame.storyBeatIndex] = true;
                gGame.storyBeatIndex++;
            }
        }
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

    if (gGame.phase == Phase::WeaponShop) {
        updateWeaponShopMenu(dt);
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

    if (gGame.phase == Phase::CarShop) {
        updateCarShopMenu(dt);
        return;
    }

    static bool pG = false;
    bool gKey = keyDown('G');
    if (gKey && !pG && (gGame.phase == Phase::Ready || gGame.phase == Phase::LevelSelect || gGame.phase == Phase::Running)) {
        gGame.currentSeason = 2;
        gGame.currentLevel = 5; // Open District
        resetGame();
        gGame.phase = Phase::Running;
        gGame.message = "SYSTEM OVERRIDE: INITIATING OPEN WORLD FRAMEWORK";
        gGame.messageTimer = 3.5f;
        gVoice.PlayActionSFX("win.wav");
    }
    pG = gKey;
    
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

    tryEnterExitVehicle();
    updateDualRunnerSystem(dt);
    updateTraffic(dt);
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
                    gGame.message = targets[i]->name + " detected! Laser shock.";
                    gGame.messageTimer = 1.0f;
                    gGame.screenShake = 0.75f;
                    gVoice.PlayActionSFX("laser.wav");
                    break;
                }
            }
        }
    }

    float averageX = (gGame.naya.position.x + gGame.sol.position.x) * 0.5f;
    float finishX = LEVEL_DEFS[gGame.currentSeason][gGame.currentLevel].finishX;
    if (averageX >= finishX && gGame.phase == Phase::Running) {
        if (isStoryMission(gGame.currentSeason, gGame.currentLevel) && gGame.storyChoice[gGame.storyChapter] == -1) {
            gGame.storyChoiceActive = true;
        } else {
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
    }

    // Save ghost data if new best time
    if (gGame.phase == Phase::Won && gGame.levelTimer < gGhostRuns[gGame.currentSeason][gGame.currentLevel].bestTime) {
        gGhostRuns[gGame.currentSeason][gGame.currentLevel].bestTime = gGame.levelTimer;
        gGhostRuns[gGame.currentSeason][gGame.currentLevel].frames = gCurrentRunFrames;
    }
}

// ============================================================================
// 3D MODEL RENDERING MODULE
// ============================================================================
static void drawDynamicShadow3D(Vector3 pos, float height, float radius, float sunX, float sunY, float dayFactor) {
    if (dayFactor < 0.15f || sunY < 0.05f) return;
    float stretch = clampf(height / (sunY + 0.12f), 1.0f, 10.0f);
    float angle = atan2f(0.3f, -sunX) * RAD2DEG;

    rlPushMatrix();
    rlTranslatef(pos.x, pos.y + 0.01f, pos.z);
    rlRotatef(angle, 0, 1, 0);
    rlScalef(stretch, 1.0f, 1.0f);
    
    // Draw elongated shadow blob using feet-base pivot
    DrawCircle3D(Vector3{ radius * 0.6f, 0, 0 }, radius, Vector3{1, 0, 0}, 90.0f, Fade(Color{10, 18, 28, 255}, 0.55f * dayFactor));
    rlPopMatrix();
}

static void drawRooftopDetail3D(const RooftopDetail& d, Color skyColor) {
    Vector3 pos = toRaylib(d.position);
    float dist = Vector3Distance(toRaylib(gCamPos), pos);
    COLORREF fogCol = applyFog(rgb(100, 105, 120), dist, RGB(skyColor.r, skyColor.g, skyColor.b));
    Color col = GdiToRaylibColor(fogCol);

    switch (d.type) {
        case 0: // Water tower
            DrawCylinder(Vector3{pos.x, pos.y + 1.5f, pos.z}, 1.2f, 1.2f, 3.0f, 8, col);
            DrawSphere(Vector3{pos.x, pos.y + 3.0f, pos.z}, 1.2f, col);
            break;
        case 1: // Antenna
            DrawCylinderEx(Vector3{pos.x, pos.y, pos.z}, Vector3{pos.x, pos.y + 5.0f, pos.z}, 0.1f, 0.02f, 4, col);
            break;
        case 2: // Satellite Dish
            rlPushMatrix();
            rlTranslatef(pos.x, pos.y + 1.0f, pos.z);
            rlRotatef(d.rotation, 0, 1, 0);
            DrawCylinderEx(Vector3{0, 0, 0}, Vector3{0.5f, 0.5f, 0}, 0.8f, 0.0f, 10, col);
            rlPopMatrix();
            break;
        case 3: // Clothesline
        {
            Vector3 endPos = {pos.x + 4.0f, pos.y, pos.z};
            DrawLine3D(Vector3{pos.x, pos.y, pos.z}, Vector3{pos.x, pos.y + 1.5f, pos.z}, col);
            DrawLine3D(Vector3{endPos.x, endPos.y, endPos.z}, Vector3{endPos.x, endPos.y + 1.5f, endPos.z}, col);
            
            Vector3 wireStart = {pos.x, pos.y + 1.4f, pos.z};
        
            Vector3 wireEnd = {endPos.x, endPos.y + 1.4f, endPos.z};
            DrawLine3D(wireStart, wireEnd, BLACK);
            
            for (int i = 1; i <= 3; i++) {
                float t = (float)i / 4.0f;
                Vector3 p = Vector3Lerp(wireStart, wireEnd, t);
                float swing = sinf(gGame.time * 2.0f + i + gGame.windSpeed * 0.2f) * 0.1f * (1.0f + gGame.windSpeed * 0.1f);
                p.x += gGame.windDir * gGame.windSpeed * 0.05f;
                DrawCube(Vector3{p.x, p.y - 0.4f, p.z + swing}, 0.5f, 0.7f, 0.1f, GdiToRaylibColor((i % 2 == 0) ? rgb(180, 40, 40) : rgb(40, 80, 180)));
            }
            break;
        }
            case 4: // Cooling Silo
            DrawCylinder(Vector3{pos.x, pos.y + 2.0f, pos.z}, 1.8f, 2.0f, 4.0f, 10, col);
            DrawSphere(Vector3{pos.x, pos.y + 4.0f, pos.z}, 1.8f, col);
            break;
        case 5: // Industrial Turbine
        {
            float fanRot = gGame.time * 8.0f;
            DrawCylinder(pos, 1.5f, 1.5f, 0.5f, 8, DARKGRAY);
            for(int i=0; i<4; i++) {
                float angle = fanRot + i * (PI/2.0f);
                DrawLine3D(pos, Vector3{pos.x + cosf(angle)*1.4f, pos.y + 0.3f, pos.z + sinf(angle)*1.4f}, col);
            }
            break;
        }
    }
}

static void drawBird3D(const Bird& b, Color skyColor) {
    Vector3 pos = toRaylib(b.position);
    float wing = sinf(b.flap) * 0.4f;
    DrawLine3D(pos, Vector3{pos.x - 0.3f, pos.y + wing, pos.z - 0.4f}, BLACK);
    DrawLine3D(pos, Vector3{pos.x - 0.3f, pos.y + wing, pos.z + 0.4f}, BLACK);
    DrawSphere(pos, 0.1f, DARKGRAY);
}

static float getBeatIntensity() {
    float t = (float)GetTime();
    if (IsMusicReady(gBGM) && IsMusicStreamPlaying(gBGM)) t = GetMusicTimePlayed(gBGM);
    float bps = 130.0f / 60.0f; // 130 BPM pulse
    return powf(1.0f - fmodf(t * bps, 1.0f), 3.0f);
}

static bool isBeatTick() {
    return getBeatIntensity() > 0.65f;
}

static void drawBuilding3D(const Building& b, bool isBackdrop, Color skyColor, float dayFactor, float beatIntensity, float sunX, float sunY) {
    float minX = b.x - b.width * 0.5f;
    float maxX = b.x + b.width * 0.5f;
    float minZ = b.z - b.depth * 0.5f;
    float maxZ = b.z + b.depth * 0.5f;
    float minY = isBackdrop ? -35.0f : -28.0f;
    float maxY = b.top;

    Vector3 center = { (minX + maxX) * 0.5f, (minY + maxY) * 0.5f, (minZ + maxZ) * 0.5f };
    Vector3 size = { maxX - minX, maxY - minY, maxZ - minZ };

    // Dynamic Fog
   
    // Dynamic Fog
    float dist = Vector3Distance(toRaylib(gCamPos), center);
    COLORREF fogCol = applyFog(b.color, dist, RGB(skyColor.r, skyColor.g, skyColor.b));
    COLORREF fogTrim = applyFog(b.trim, dist, RGB(skyColor.r, skyColor.g, skyColor.b));

    

    DrawCube(center, size.x, size.y, size.z, GdiToRaylibColor(fogCol));

    // Procedural Windows Grid for advanced facade detail
    if (dist < 220.0f) {
        int rows = (int)(size.y / 2.8f);
        int cols = (int)(size.x / 3.2f);
        if (rows > 2 && cols > 1) {
            for (int i = 1; i < rows - 1; i++) {
                float winY = maxY - i * 2.8f;
                if (winY < minY + 2.0f) break;
                for (int j = 0; j < cols; j++) {
                    // Hash-like deterministic randomness for window states
                    unsigned int h = (unsigned int)(b.x * 10 + b.z + i * 13 + j);
                    if (h % 6 == 0) {
                        float winX = minX + (j + 0.5f) * (size.x / cols);
                        Color winColor = (h % 11 == 0) ? MAGENTA : ((h % 13 == 0) ? SKYBLUE : Color{255, 240, 150, 180});
                        float nightPresence = clampf(1.0f - dayFactor, 0.0f, 1.0f);
                        winColor.a = (unsigned char)(nightPresence * (120.0f + 135.0f * beatIntensity));
                        // Only draw windows on the visible side faces (Z planes)
                        DrawCube(Vector3{winX, winY, minZ - 0.02f}, 0.9f, 0.7f, 0.05f, winColor);
                        DrawCube(Vector3{winX, winY, maxZ + 0.02f}, 0.9f, 0.7f, 0.05f, winColor);
                    }
                }
            }
        }
    }

    if (!isBackdrop) {
        float ledgeH = 0.75f;
        float ledgeT = 0.45f;
        Color trimColor = GdiToRaylibColor(fogTrim);
        float pulse = clampf(1.0f - dayFactor, 0.0f, 1.0f) * 90.0f * beatIntensity;
        trimColor.r = (unsigned char)std::min(255.0f, (float)trimColor.r + pulse);
        trimColor.g = (unsigned char)std::min(255.0f, (float)trimColor.g + pulse);
        trimColor.b = (unsigned char)std::min(255.0f, (float)trimColor.b + pulse);

        // Realistic Rooftop: Parapet Walls (Ledges)
        Color ledgeCol = GdiToRaylibColor(shade(fogCol, 0.75f));
        DrawCube(Vector3{b.x, maxY + ledgeH*0.5f, minZ}, b.width, ledgeH, ledgeT, ledgeCol);
        DrawCube(Vector3{b.x, maxY + ledgeH*0.5f, maxZ}, b.width, ledgeH, ledgeT, ledgeCol);
        DrawCube(Vector3{minX, maxY + ledgeH*0.5f, b.z}, ledgeT, ledgeH, b.depth, ledgeCol);
        DrawCube(Vector3{maxX, maxY + ledgeH*0.5f, b.z}, ledgeT, ledgeH, b.depth, ledgeCol);

        // Advanced Neon Accents along the ledge top
        DrawLine3D(Vector3{minX, maxY + ledgeH, minZ}, Vector3{maxX, maxY + ledgeH, minZ}, trimColor);
        DrawLine3D(Vector3{maxX, maxY + ledgeH, minZ}, Vector3{maxX, maxY + ledgeH, maxZ}, trimColor);
        DrawLine3D(Vector3{maxX, maxY + ledgeH, maxZ}, Vector3{minX, maxY + ledgeH, maxZ}, trimColor);
        DrawLine3D(Vector3{minX, maxY + ledgeH, maxZ}, Vector3{minX, maxY + ledgeH, minZ}, trimColor);

        // Roof Clutter: Decorative mechanical units (HVAC, Pipes)
        if (dist < 150.0f) {
            DrawCube(Vector3{minX + b.width*0.2f, maxY + 0.5f, minZ + b.depth*0.4f}, 1.5f, 1.0f, 1.5f, GRAY);
            DrawSphere(Vector3{minX + b.width*0.2f, maxY + 1.1f, minZ + b.depth*0.4f}, 0.6f, DARKGRAY);
            if (b.width > 20.0f) {
                DrawCube(Vector3{maxX - 5.0f, maxY + 0.4f, b.z}, 2.2f, 0.8f, 3.5f, Color{40, 45, 55, 255});
            }
        }

        // Side vertical neon tubes
        DrawLine3D(Vector3{minX, minY, minZ}, Vector3{minX, maxY + ledgeH, minZ}, trimColor);
        DrawLine3D(Vector3{maxX, minY, minZ}, Vector3{maxX, maxY + ledgeH, minZ}, trimColor);
        DrawLine3D(Vector3{maxX, minY, maxZ}, Vector3{maxX, maxY + ledgeH, maxZ}, trimColor);
        DrawLine3D(Vector3{minX, minY, maxZ}, Vector3{minX, maxY + ledgeH, maxZ}, trimColor);
    }
}

static void drawObstacle3D(const Obstacle& obs, Color skyColor, float dayFactor, float beatIntensity, float sunX, float sunY) {
    float minX = obs.x - obs.width * 0.5f;
    float maxX = obs.x + obs.width * 0.5f;
    float minZ = obs.z - obs.depth * 0.5f;
    float maxZ = obs.z + obs.depth * 0.5f;
    float minY = obs.bottom;
    float maxY = obs.top;

    Vector3 center = { (minX + maxX) * 0.5f, (minY + maxY) * 0.5f, (minZ + maxZ) * 0.5f };
    Vector3 size = { maxX - minX, maxY - minY, maxZ - minZ };

    float dist = Vector3Distance(toRaylib(gCamPos), center);
    COLORREF fogCol = applyFog(obs.color, dist, RGB(skyColor.r, skyColor.g, skyColor.b));
    COLORREF fogTrim = applyFog(obs.trim, dist, RGB(skyColor.r, skyColor.g, skyColor.b));

    // Dynamic Shadow for Obstacles
    drawDynamicShadow3D(Vector3{obs.x, obs.bottom, obs.z}, (maxY - minY), (size.x + size.z)*0.25f, sunX, sunY, dayFactor);

    DrawCube(center, size.x, size.y, size.z, GdiToRaylibColor(fogCol));

    // Advanced geometry for specific obstacle types
    if (obs.kind == "billboard" && dist < 180.0f) {
        Color bCol = GdiToRaylibColor(obs.trim);
        DrawCube(Vector3{obs.x, center.y, maxZ + 0.05f}, size.x * 0.85f, size.y * 0.85f, 0.1f, bCol);
    } else if (obs.kind == "vent" && dist < 120.0f) {
        for (int i = 0; i < 3; i++) {
            float slatY = minY + (i + 1) * (size.y / 4.0f);
            DrawLine3D(Vector3{minX, slatY, minZ - 0.01f}, Vector3{maxX, slatY, minZ - 0.01f}, BLACK);
        }
    }

    float y = obs.top + 0.05f;
    Color trimColor = GdiToRaylibColor(fogTrim);
    float pulse = clampf(1.0f - dayFactor, 0.0f, 1.0f) * 80.0f * beatIntensity;
    trimColor.r = (unsigned char)std::min(255.0f, (float)trimColor.r + pulse);
    trimColor.g = (unsigned char)std::min(255.0f, (float)trimColor.g + pulse);
    trimColor.b = (unsigned char)std::min(255.0f, (float)trimColor.b + pulse);

    DrawLine3D(Vector3{minX, y, minZ}, Vector3{maxX, y, minZ}, trimColor);
    DrawLine3D(Vector3{maxX, y, minZ}, Vector3{maxX, y, maxZ}, trimColor);
    DrawLine3D(Vector3{maxX, y, maxZ}, Vector3{minX, y, maxZ}, trimColor);
    DrawLine3D(Vector3{minX, y, maxZ}, Vector3{minX, y, minZ}, trimColor);
}

static void drawMovingPlatform3D(const MovingPlatform& p, Color skyColor, float dayFactor, float beatIntensity, float sunX, float sunY) {
    float minX = p.x - p.width * 0.5f;
    float maxX = p.x + p.width * 0.5f;
    float minZ = p.z - p.depth * 0.5f;
    float maxZ = p.z + p.depth * 0.5f;
    float minY = -12.0f;
    float maxY = p.top;

    Vector3 center = { (minX + maxX) * 0.5f, (minY + maxY) * 0.5f, (minZ + maxZ) * 0.5f };
    Vector3 size = { maxX - minX, maxY - minY, maxZ - minZ };

    float dist = Vector3Distance(toRaylib(gCamPos), center);
    COLORREF fogCol = applyFog(p.color, dist, RGB(skyColor.r, skyColor.g, skyColor.b));
    COLORREF fogTrim = applyFog(p.trim, dist, RGB(skyColor.r, skyColor.g, skyColor.b));

    // Dynamic Shadow for Moving Platforms
    drawDynamicShadow3D(Vector3{p.x, p.top - 0.1f, p.z}, 6.0f, (size.x + size.z)*0.25f, sunX, sunY, dayFactor);

    DrawCube(center, size.x, size.y, size.z, GdiToRaylibColor(fogCol));

    float y = p.top + 0.05f;
    Color trimColor = GdiToRaylibColor(fogTrim);
    float pulse = clampf(1.0f - dayFactor, 0.0f, 1.0f) * 100.0f * beatIntensity;
    trimColor.r = (unsigned char)std::min(255.0f, (float)trimColor.r + pulse);
    trimColor.g = (unsigned char)std::min(255.0f, (float)trimColor.g + pulse);
    trimColor.b = (unsigned char)std::min(255.0f, (float)trimColor.b + pulse);

    DrawLine3D(Vector3{minX, y, minZ}, Vector3{maxX, y, minZ}, trimColor);
    DrawLine3D(Vector3{maxX, y, minZ}, Vector3{maxX, y, maxZ}, trimColor);
    DrawLine3D(Vector3{maxX, y, maxZ}, Vector3{minX, y, maxZ}, trimColor);
    DrawLine3D(Vector3{minX, y, maxZ}, Vector3{minX, y, minZ}, trimColor);
}

static void drawHair3D(Vector3 headPos, Color hairColor, int hairStyle, float scale) {
    switch (hairStyle) {
        case HAIR_BOB:
            DrawSphere(Vector3{headPos.x, headPos.y + 0.1f, headPos.z}, scale * 1.1f, hairColor);
            DrawSphere(Vector3{headPos.x - 0.15f, headPos.y - 0.12f, headPos.z}, scale * 0.9f, hairColor);
            DrawSphere(Vector3{headPos.x + 0.15f, headPos.y - 0.12f, headPos.z}, scale * 0.9f, hairColor);
            break;
        case HAIR_PONYTAIL:
            DrawSphere(Vector3{headPos.x, headPos.y + 0.1f, headPos.z}, scale * 1.0f, hairColor);
            for (int i = 0; i < 5; i++) {
                float t = (float)i * 0.15f;
                float wave = std::sin(gGame.time * 10.0f - i) * 0.08f;
                DrawSphere(Vector3{headPos.x - 0.2f - t, headPos.y + wave, headPos.z}, scale * (0.8f - i * 0.1f), hairColor);
            }
            break;
        case HAIR_SHORT:
            DrawSphere(Vector3{headPos.x, headPos.y + 0.1f, headPos.z}, scale * 1.0f, hairColor);
            break;
        case HAIR_LONG:
            DrawSphere(Vector3{headPos.x, headPos.y + 0.1f, headPos.z}, scale * 1.1f, hairColor);
            DrawCube(Vector3{headPos.x - 0.18f, headPos.y - 0.2f, headPos.z}, 0.15f, 0.6f, 0.5f, hairColor);
            break;
        case HAIR_SPIKY:
            DrawSphere(Vector3{headPos.x, headPos.y + 0.1f, headPos.z}, scale * 0.9f, hairColor);
            for (int i = 0; i < 6; i++) {
                float angle = (float)i * (PI / 3.0f);
                Vector3 tip = {headPos.x + std::cos(angle)*0.25f, headPos.y + 0.3f, headPos.z + std::sin(angle)*0.25f};
                DrawCylinderEx(headPos, tip, 0.1f, 0.0f, 4, hairColor);
            }
            break;
    }
}

static Color runnerNeonColor(const Runner& r) {
    COLORREF identityNeon = (r.name == "Naya") ? RGB(255, 40, 210) : RGB(65, 245, 255);
    return GdiToRaylibColor(lerpColor(r.trail, identityNeon, 0.45f));
}

static void drawNeonTube3D(Vector3 start, Vector3 end, float radius, Color neon, float glowStrength) {
    float strength = clampf(glowStrength, 0.0f, 1.0f);
    if (strength <= 0.01f) return;

    DrawCylinderEx(start, end, radius * 4.0f, radius * 3.6f, 10, Fade(neon, 0.10f * strength));
    DrawCylinderEx(start, end, radius * 2.1f, radius * 1.9f, 10, Fade(neon, 0.32f * strength));
    DrawCylinderEx(start, end, radius, radius, 10, neon);
    DrawCylinderEx(start, end, radius * 0.35f, radius * 0.35f, 8, Fade(WHITE, 0.75f * strength));
}

static void drawRunnerNeonAura3D(Vector3 posHead, Vector3 posChest, Vector3 posHips, float groundY, Color neon, float glowStrength, float heightScale) {
    float strength = clampf(glowStrength, 0.0f, 1.0f);
    if (strength <= 0.01f) return;

    DrawSphere(posChest, (0.78f + 0.26f * strength) * heightScale, Fade(neon, 0.10f * strength));
    DrawSphere(posHead, 0.48f * heightScale, Fade(neon, 0.08f * strength));
    DrawSphere(posHips, 0.58f * heightScale, Fade(neon, 0.07f * strength));
    DrawCircle3D(Vector3{posChest.x, groundY + 0.05f, posChest.z}, 1.15f + 0.5f * strength, Vector3{1, 0, 0}, 90.0f, Fade(neon, 0.22f * strength));
    DrawCircle3D(Vector3{posChest.x, groundY + 0.06f, posChest.z}, 0.68f + 0.25f * strength, Vector3{1, 0, 0}, 90.0f, Fade(WHITE, 0.10f * strength));
}

static void drawArm3D(Vector3 jointPos, int side, float swingAngle, Color skin, Color suit, Color gear, Color neon, float glowStrength) {
    float angleRad = swingAngle * DEG2RAD;
    float segLen = 0.38f;
    Vector3 elbowPos = {
        jointPos.x + std::sin(angleRad) * segLen,
        jointPos.y - std::cos(angleRad) * segLen,
        jointPos.z + side * 0.04f
    };
    Vector3 handPos = {
        elbowPos.x + std::sin(angleRad * 1.2f) * (segLen * 0.9f),
        elbowPos.y - std::cos(angleRad * 1.2f) * (segLen * 0.9f),
        elbowPos.z
    };
    
    // Shoulder volume
    DrawSphere(jointPos, 0.14f, gear);
    // Bicep/Tricep - Anatomical taper
    DrawCylinderEx(jointPos, elbowPos, 0.11f, 0.09f, 8, suit);
    // Forearm
    DrawCylinderEx(elbowPos, handPos, 0.09f, 0.07f, 8, skin);
    // Elbow and Hand
    DrawSphere(elbowPos, 0.10f, gear);
    DrawSphere(handPos, 0.09f, gear);

    drawNeonTube3D(jointPos, elbowPos, 0.026f, neon, glowStrength * 0.82f);
    drawNeonTube3D(elbowPos, handPos, 0.022f, neon, glowStrength * 0.78f);
    DrawSphere(handPos, 0.13f, Fade(neon, 0.30f * glowStrength));
}

static void drawLeg3D(Vector3 jointPos, int side, float strideAngle, Color suit, Color gear, float heightScale, Color neon, float glowStrength) {
    float angleRad = strideAngle * DEG2RAD;
    float segLen = 0.48f * heightScale;
    Vector3 kneePos = {
        jointPos.x + std::sin(angleRad) * segLen,
        jointPos.y - std::cos(angleRad) * segLen,
        jointPos.z
    };
    Vector3 footPos = {
        kneePos.x + std::sin(angleRad * 0.85f) * segLen,
        kneePos.y - std::cos(angleRad * 0.85f) * segLen,
        kneePos.z
    };
    
    // Thigh - Humanly muscularity
    DrawCylinderEx(jointPos, kneePos, 0.18f, 0.14f, 10, suit);
    // Calf
    DrawCylinderEx(kneePos, footPos, 0.14f, 0.11f, 8, suit);
    // Knee Joint
    DrawSphere(kneePos, 0.15f, gear);
    
    // Refined Boot with distinct sole
    DrawCube(footPos, 0.32f, 0.18f, 0.22f, gear);
    DrawCube(Vector3{footPos.x + 0.08f, footPos.y - 0.05f, footPos.z}, 0.15f, 0.10f, 0.20f, BLACK); 
    DrawCube(Vector3{footPos.x, footPos.y - 0.10f, footPos.z}, 0.34f, 0.04f, 0.24f, BLACK); 

    drawNeonTube3D(jointPos, kneePos, 0.030f, neon, glowStrength * 0.78f);
    drawNeonTube3D(kneePos, footPos, 0.026f, neon, glowStrength * 0.82f);
    DrawSphere(kneePos, 0.20f, Fade(neon, 0.18f * glowStrength));
    DrawCircle3D(Vector3{footPos.x, footPos.y - 0.12f, footPos.z}, 0.30f, Vector3{1, 0, 0}, 90.0f, Fade(neon, 0.32f * glowStrength));
}

static void drawHackTerminal3D(const HackTerminal& ht, Color skyColor) {
    if (ht.used) return;
    Vector3 pos = toRaylib(ht.position);
    float dist = Vector3Distance(toRaylib(gCamPos), pos);
    Color bodyCol = GdiToRaylibColor(applyFog(rgb(40, 40, 50), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    Color screenCol = GdiToRaylibColor(applyFog(rgb(0, 255, 100), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    float glow = (sinf(gGame.time * 5.0f) * 0.5f + 0.5f) * 0.5f;
    screenCol.a = (unsigned char)((0.5f + glow) * 255);

    DrawCube(Vector3{pos.x, pos.y + 0.75f, pos.z}, 0.8f, 1.5f, 0.4f, bodyCol);
    DrawCube(Vector3{pos.x + 0.35f, pos.y + 1.1f, pos.z}, 0.15f, 0.6f, 0.3f, screenCol);
}

static void drawHazard3D(const Hazard& h, Color skyColor) {
    Vector3 pos = toRaylib(h.position);
    float dist = Vector3Distance(toRaylib(gCamPos), pos);
    
    if (h.type == HazardType::Barrel) {
        Color col = GdiToRaylibColor(applyFog(rgb(200, 40, 40), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
        DrawCylinder(Vector3{pos.x, pos.y + 0.8f, pos.z}, 0.5f, 0.5f, 1.6f, 8, col);
        DrawCylinderWires(Vector3{pos.x, pos.y + 0.8f, pos.z}, 0.51f, 0.51f, 1.6f, 8, BLACK);
    } else if (h.type == HazardType::Substation) {
        Color body = GdiToRaylibColor(applyFog(rgb(60, 60, 70), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
        DrawCube(Vector3{pos.x, pos.y + 1.5f, pos.z}, 2.0f, 3.0f, 2.0f, body);
        
        if (h.triggered) {
            float beat = getBeatIntensity();
            DrawCircle3D(Vector3{pos.x, pos.y + 0.1f, pos.z}, 12.0f, Vector3{1,0,0}, 90.0f, Fade(SKYBLUE, 0.3f + 0.2f * beat));
            // Electricity bolts
            for (int i = 0; i < 3; i++) {
                Vector3 start = { pos.x, pos.y + 2.5f, pos.z };
                Vector3 hPos = { h.position.x + (float)(rand()%20-10)*0.5f, h.position.y + (float)(rand()%10)*0.3f, h.position.z + (float)(rand()%20-10)*0.5f };
                DrawLine3D(start, hPos, SKYBLUE);
            }
        }
    }
}

static void drawRunner3D(const Runner& r, Color skyColor, float sunX, float sunY, float dayFactor) {
    float bob = r.grounded ? std::sin(gGame.time * 14.0f + r.position.x) * 0.12f : 0.0f;
    float rx = r.position.x;
    float ry = r.position.y + bob;
    float rz = r.position.z;
    
    float chest = 1.0f; float hips = 1.0f; float height = 1.0f; float shoulder = 1.0f;
    switch (r.bodyType) {
        case BODY_CURVY: chest = 1.35f; hips = 1.5f; break;
        case BODY_SLIM: chest = 0.8f; hips = 0.8f; shoulder = 0.85f; break;
        case BODY_TALL: height = 1.2f; break;
    }
    
    if (r.slideTimer > 0.0f) {
        height *= 0.48f;
        chest *= 1.30f;
        hips *= 1.30f;
        ry -= 0.3f;
    }

    // Breathing expansion cycle logic
    float breath = 1.0f + 0.04f * sinf(r.breathingCycle);
    chest *= breath;

    Vector3 posHead = { rx, ry + 1.65f * height, rz };
    Vector3 posChest = { rx, ry + 1.30f * height, rz };
    Vector3 posWaist = { rx, ry + 0.85f * height, rz };
    Vector3 posHips = { rx, ry + 0.6f * height, rz };
    
    float dist = Vector3Distance(toRaylib(gCamPos), posChest);
    COLORREF fSkin = applyFog(r.skin, dist, RGB(skyColor.r, skyColor.g, skyColor.b));
    COLORREF fSuit = applyFog(r.hitTimer > 0.0f ? rgb(255, 50, 50) : r.suit, dist, RGB(skyColor.r, skyColor.g, skyColor.b));
    COLORREF fHair = applyFog(r.hair, dist, RGB(skyColor.r, skyColor.g, skyColor.b));
    COLORREF fGear = applyFog(r.gear, dist, RGB(skyColor.r, skyColor.g, skyColor.b));
    COLORREF fTrim = applyFog(r.trim, dist, RGB(skyColor.r, skyColor.g, skyColor.b));

    Color cSkin = GdiToRaylibColor(fSkin);
    Color cSuit = GdiToRaylibColor(fSuit);
    Color cHair = GdiToRaylibColor(fHair);
    Color cGear = GdiToRaylibColor(fGear);
    Color cTrim = GdiToRaylibColor(fTrim);
    Color cNeon = runnerNeonColor(r);
    float nightFactor = clampf(1.0f - dayFactor, 0.0f, 1.0f);
    float beatGlow = getBeatIntensity();
    float motionGlow = clampf((std::fabs(r.velocity.x) + std::fabs(r.velocity.y) * 0.35f) / 32.0f, 0.0f, 1.0f);
    float actionGlow = (r.dashTimer > 0.0f || r.vaultTimer > 0.0f || r.isGrappling || r.isFiringWeapon) ? 0.28f : 0.0f;
    float syncGlow = clampf(gGame.sync / 100.0f, 0.0f, 1.0f) * 0.18f;
    float neonStrength = clampf(0.24f + nightFactor * 0.56f + beatGlow * 0.24f + motionGlow * 0.18f + actionGlow + syncGlow, 0.26f, 1.0f);

    // Dynamic Stretching Shadow
    drawDynamicShadow3D(Vector3{rx, r.position.y, rz}, 1.8f * height, 0.55f, sunX, sunY, dayFactor);
    drawRunnerNeonAura3D(posHead, posChest, posHips, r.position.y, cNeon, neonStrength, height);

    // 3D Mesh Assemblies - Humanly Features
    // Head: Braincase + Jawline profile
    DrawSphere(posHead, 0.28f, cSkin);
    Vector3 posJaw = { rx + 0.06f * r.facing, posHead.y - 0.12f, rz };
    DrawSphere(posJaw, 0.18f, cSkin);
    
    // Contoured neon visor
    drawNeonTube3D(Vector3{rx - 0.18f, posHead.y + 0.02f, rz + 0.20f}, Vector3{rx + 0.18f, posHead.y + 0.02f, rz + 0.20f}, 0.060f, cNeon, neonStrength);

    drawHair3D(posHead, cHair, r.hairStyle, 0.30f);
    
    // Neck transition
    DrawCylinderEx(posChest, posHead, 0.12f, 0.10f, 8, cSkin);

    // Torso: Tapered Chest to Waist
    DrawSphere(posChest, 0.38f * chest, cSuit);
    DrawCylinderEx(posWaist, posChest, 0.24f * hips, 0.34f * chest, 12, cSuit);
    DrawSphere(posHips, 0.30f * hips, cSuit);
    
    // Backpack
    DrawCube(Vector3{rx - 0.25f, posChest.y - 0.1f, rz}, 0.22f, 0.50f * height, 0.38f * chest, cGear);
    DrawCube(Vector3{rx - 0.25f, posChest.y - 0.15f, rz}, 0.24f, 0.12f, 0.28f, cTrim);
    drawNeonTube3D(Vector3{rx, posChest.y + 0.20f, rz + 0.37f}, Vector3{rx, posWaist.y - 0.08f, rz + 0.32f}, 0.030f, cNeon, neonStrength);
    drawNeonTube3D(Vector3{rx - 0.22f, posChest.y + 0.02f, rz + 0.39f}, Vector3{rx + 0.22f, posChest.y + 0.02f, rz + 0.39f}, 0.024f, cNeon, neonStrength * 0.86f);
    drawNeonTube3D(Vector3{rx - 0.36f, posChest.y + 0.12f, rz - 0.22f}, Vector3{rx - 0.36f, posChest.y - 0.34f, rz - 0.22f}, 0.020f, cNeon, neonStrength * 0.75f);

    // Limb Animations (simplified for 3D)
    float armSwing = (r.grounded) ? std::sin(gGame.time * 12.0f + r.position.x) * 35.0f : 0.0f;
    if (r.slideTimer > 0.0f) armSwing = 82.0f;
    drawArm3D(Vector3{rx, posChest.y + 0.1f, rz - 0.36f * shoulder}, -1, armSwing, cSkin, cSuit, cGear, cNeon, neonStrength);
    drawArm3D(Vector3{rx, posChest.y + 0.1f, rz + 0.36f * shoulder}, 1, -armSwing, cSkin, cSuit, cGear, cNeon, neonStrength);
    
    float stride = (r.grounded) ? std::sin(gGame.time * 16.0f + r.position.x) * 45.0f : 0.0f;
    if (r.slideTimer > 0.0f) stride = -82.0f;
    drawLeg3D(Vector3{rx, posHips.y - 0.1f, rz - 0.16f}, -1, stride, cSuit, cGear, height, cNeon, neonStrength);
    drawLeg3D(Vector3{rx, posHips.y - 0.1f, rz + 0.16f}, 1, -stride, cSuit, cGear, height, cNeon, neonStrength);
    
    // Trail Effects
    if (r.dashTimer > 0.0f || r.vaultTimer > 0.0f) {
        int side = r.facing >= 0.0f ? 1 : -1;
        Vector3 start = { rx, posChest.y, rz };
        Vector3 end = { rx - side * 2.8f, posChest.y - 0.2f, rz };
        DrawLine3D(start, end, GdiToRaylibColor(r.trail));
        DrawLine3D(Vector3{start.x, start.y + 0.15f, start.z}, Vector3{end.x, end.y + 0.15f, end.z}, WHITE);
    }

    if (r.isFiringWeapon) {
        Vector3 start = { rx, posChest.y, rz };
        Vector3 end = toRaylib(r.weaponTarget);
        DrawLine3D(start, end, GdiToRaylibColor(r.trail));
        DrawLine3D(Vector3{start.x, start.y + 0.05f, start.z}, Vector3{end.x, end.y + 0.05f, end.z}, WHITE);
        DrawSphere(end, 0.45f, GdiToRaylibColor(r.trail));
    }

    if (r.isGrappling) {
        Vector3 start = { rx, posHead.y, rz };
        Vector3 end = toRaylib(r.grappleAnchor);
        DrawLine3D(start, end, LIGHTGRAY);
        DrawSphere(end, 0.3f, GdiToRaylibColor(r.trail));
        DrawCircle3D(end, 0.6f, Vector3{1, 0, 0}, 90.0f, Fade(WHITE, 0.5f));
    }

    // Sync overlink makes the always-on neon bloom harder.
    if (gGame.sync > 70.0f) {
        float pulse = (sinf(gGame.time * 8.0f) * 0.5f + 0.5f);
        DrawSphere(posChest, 0.44f + pulse * 0.18f, Fade(cNeon, 0.26f * (gGame.sync / 100.0f)));
        DrawCircle3D(Vector3{rx, r.position.y + 0.08f, rz}, 1.75f + pulse * 0.35f, Vector3{1, 0, 0}, 90.0f, Fade(cNeon, 0.22f * (gGame.sync / 100.0f)));
    }
}

static void drawGhostRunner3D(const Runner& r, Color skyColor, float sunX, float sunY, float dayFactor) {
    // Check if ghost data exists for the current level
    if (gGhostRuns[gGame.currentSeason][gGame.currentLevel].bestTime == 999999.0f || gGhostRuns[gGame.currentSeason][gGame.currentLevel].frames.empty()) {
        return; // No ghost to draw
    }

    // Determine current ghost frame based on playback time
    int frameIndex = (int)(gGame.ghostPlaybackTime * 60.0f); // Assuming 60 FPS recording
    if (frameIndex >= gGhostRuns[gGame.currentSeason][gGame.currentLevel].frames.size()) {
        frameIndex = gGhostRuns[gGame.currentSeason][gGame.currentLevel].frames.size() - 1; // Clamp to last frame
    }
    if (frameIndex < 0) frameIndex = 0;

    const GhostFrame& ghostFrame = gGhostRuns[gGame.currentSeason][gGame.currentLevel].frames[frameIndex];

    // Create a temporary runner for rendering the ghost
    Runner ghostR = r; // Copy current runner's appearance
    ghostR.position = ghostFrame.position;
    ghostR.facing = ghostFrame.facing;

    // Translucent Dynamic Shadow for Ghost
    drawDynamicShadow3D(Vector3{ghostR.position.x, ghostR.position.y, ghostR.position.z}, 1.8f, 0.55f, sunX, sunY, dayFactor * 0.3f);

    // Apply translucency
    float alpha = 0.35f; // Adjust as needed
    Color cSkin = Fade(GdiToRaylibColor(applyFog(ghostR.skin, Vector3Distance(toRaylib(gCamPos), toRaylib(ghostR.position)), RGB(skyColor.r, skyColor.g, skyColor.b))), alpha);
    Color cSuit = Fade(GdiToRaylibColor(applyFog(ghostR.suit, Vector3Distance(toRaylib(gCamPos), toRaylib(ghostR.position)), RGB(skyColor.r, skyColor.g, skyColor.b))), alpha);
    Color cHair = Fade(GdiToRaylibColor(applyFog(ghostR.hair, Vector3Distance(toRaylib(gCamPos), toRaylib(ghostR.position)), RGB(skyColor.r, skyColor.g, skyColor.b))), alpha);
    Color cGear = Fade(GdiToRaylibColor(applyFog(ghostR.gear, Vector3Distance(toRaylib(gCamPos), toRaylib(ghostR.position)), RGB(skyColor.r, skyColor.g, skyColor.b))), alpha);
    Color cTrim = Fade(GdiToRaylibColor(applyFog(ghostR.trim, Vector3Distance(toRaylib(gCamPos), toRaylib(ghostR.position)), RGB(skyColor.r, skyColor.g, skyColor.b))), alpha);

    // Mirror humanly anatomical logic for the ghost
    Vector3 posHead = { ghostR.position.x, ghostR.position.y + 1.65f, ghostR.position.z };
    Vector3 posChest = { ghostR.position.x, ghostR.position.y + 1.30f, ghostR.position.z };
    Vector3 posWaist = { ghostR.position.x, ghostR.position.y + 0.85f, ghostR.position.z };
    Vector3 posHips = { ghostR.position.x, ghostR.position.y + 0.6f, ghostR.position.z };

    DrawSphere(posHead, 0.28f, cSkin);
    Vector3 posJaw = { ghostR.position.x + 0.06f * ghostR.facing, posHead.y - 0.12f, ghostR.position.z };
    DrawSphere(posJaw, 0.18f, cSkin);
    
    DrawSphere(posChest, 0.38f, cSuit);
    DrawCylinderEx(posWaist, posChest, 0.24f, 0.34f, 12, cSuit);
    DrawSphere(posHips, 0.30f, cSuit);

    // Ghosts keep simplified limbs for performance but follow anatomical attachment
    DrawCylinderEx(posChest, Vector3{posChest.x, posChest.y - 0.5f, posChest.z - 0.4f}, 0.10f, 0.08f, 6, cSuit);
    DrawCylinderEx(posChest, Vector3{posChest.x, posChest.y - 0.5f, posChest.z + 0.4f}, 0.10f, 0.08f, 6, cSuit);
}

static void drawKite3D() {
    Vector3 center = Vector3{ gKite.position.x, gKite.position.y, gKite.position.z };
    
    Vector3 top = { center.x, center.y + 0.6f, center.z };
    Vector3 bottom = { center.x, center.y - 0.6f, center.z };
    Vector3 left = { center.x - 0.3f, center.y, center.z - 0.5f };
    Vector3 right = { center.x - 0.3f, center.y, center.z + 0.5f };
    
    DrawTriangle3D(top, left, bottom, GOLD);
    DrawTriangle3D(top, bottom, right, ORANGE);
    DrawTriangle3D(top, right, left, YELLOW);
    
    DrawLine3D(top, bottom, BLACK);
    DrawLine3D(left, right, BLACK);
    
    for (size_t i = 1; i < gKite.tailSegments.size(); ++i) {
        Vector3 p1 = Vector3{ gKite.tailSegments[i-1].x, gKite.tailSegments[i-1].y, gKite.tailSegments[i-1].z };
        Vector3 p2 = Vector3{ gKite.tailSegments[i].x, gKite.tailSegments[i].y, gKite.tailSegments[i].z };
        Color col = GdiToRaylibColor(lerpColor(RGB(255,0,0), RGB(255,255,0), (float)i / (float)gKite.tailSegments.size()));
        DrawLine3D(p1, p2, col);
        if (i % 2 == 0) {
            DrawSphere(p2, 0.08f, col);
        }
    }
}

static void drawDrone3D(const Drone& d, Color skyColor) {
    Vector3 center = Vector3{ d.position.x, d.position.y, d.position.z };
    
    float dist = Vector3Distance(toRaylib(gCamPos), center);
    COLORREF baseCol = d.isBoss ? rgb(40, 20, 60) : rgb(60, 60, 70);
    Color body = GdiToRaylibColor(applyFog(baseCol, dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    Color glow = GdiToRaylibColor(applyFog(rgb(255,0,0), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    float scale = d.isBoss ? 3.0f : 1.0f;

    DrawSphere(center, 0.4f * scale, body);
    DrawSphere(Vector3{center.x + 0.25f * scale, center.y, center.z}, 0.15f * scale, glow);
    
    if (d.isBoss) {
        // Multiple "eye" scanners for the boss
        DrawSphere(Vector3{center.x + 0.15f * scale, center.y + 0.2f * scale, center.z + 0.2f * scale}, 0.08f * scale, glow);
        DrawSphere(Vector3{center.x + 0.15f * scale, center.y + 0.2f * scale, center.z - 0.2f * scale}, 0.08f * scale, glow);
    }

    float rotorAngle = gGame.time * 20.0f;
    Vector3 rotorL = Vector3{ center.x, center.y, center.z - 0.6f };
    Vector3 rotorR = Vector3{ center.x, center.y, center.z + 0.6f };
    
    DrawCylinderEx(center, rotorL, 0.05f, 0.05f, 6, body);
    DrawCylinderEx(center, rotorR, 0.05f, 0.05f, 6, body);
    
    Vector3 bladeL1 = { rotorL.x + std::cos(rotorAngle)*0.3f, rotorL.y, rotorL.z + std::sin(rotorAngle)*0.3f };
    Vector3 bladeL2 = { rotorL.x - std::cos(rotorAngle)*0.3f, rotorL.y, rotorL.z - std::sin(rotorAngle)*0.3f };
    DrawLine3D(bladeL1, bladeL2, BLACK);
    
    Vector3 bladeR1 = { rotorR.x + std::sin(rotorAngle)*0.3f, rotorR.y, rotorR.z + std::cos(rotorAngle)*0.3f };
    Vector3 bladeR2 = { rotorR.x - std::sin(rotorAngle)*0.3f, rotorR.y, rotorR.z - std::cos(rotorAngle)*0.3f };
    DrawLine3D(bladeR1, bladeR2, BLACK);
    
    if (d.isFiring) {
        Vector3 target = Vector3{ d.laserTarget.x, d.laserTarget.y, d.laserTarget.z };
        DrawLine3D(center, target, RED);
        if (d.isBoss) DrawLine3D(Vector3{center.x, center.y + 0.2f, center.z}, target, WHITE);
        DrawSphere(target, 0.12f, RED);
    }

    if (d.isBoss && d.isFiringSecondary) {
        Vector3 target = Vector3{ d.laserTargetSecondary.x, d.laserTargetSecondary.y, d.laserTargetSecondary.z };
        DrawLine3D(center, target, RED);
        DrawLine3D(Vector3{center.x, center.y + 0.2f, center.z}, target, WHITE);
        DrawSphere(target, 0.12f, RED);
    }
}

static void drawFlyingCar3D(const FlyingCar& car, Color skyColor) {
    Vector3 dir = { car.velocity.x, car.velocity.y, car.velocity.z };
    float len = length(car.velocity);
    if (len > 0.001f) {
        dir = { dir.x / len, dir.y / len, dir.z / len };
    } else {
        dir = { 1, 0, 0 };
    }
    
    Vector3 head = Vector3{ car.position.x, car.position.y, car.position.z };
    Vector3 tail = Vector3{ car.position.x - dir.x * car.length, car.position.y - dir.y * car.length, car.position.z - dir.z * car.length };
    
    float dist = Vector3Distance(toRaylib(gCamPos), head);
    Color cChassis = GdiToRaylibColor(applyFog(car.color, dist, RGB(skyColor.r, skyColor.g, skyColor.b)));

    DrawCylinderEx(tail, head, 0.25f, 0.25f, 6, cChassis);
    DrawSphere(head, 0.35f, WHITE);
    DrawSphere(tail, 0.30f, RED);
}

static void drawPlane3D(const Plane& plane, Color skyColor) {
    if (!plane.active) return;
    
    Vector3 center = Vector3{ plane.position.x, plane.position.y, plane.position.z };
    Vector3 nose = Vector3{ plane.position.x + plane.scale * 2.8f, plane.position.y, plane.position.z };
    Vector3 tail = Vector3{ plane.position.x - plane.scale * 2.5f, plane.position.y, plane.position.z };
    Vector3 wingA = Vector3{ plane.position.x - plane.scale * 0.2f, plane.position.y, plane.position.z - plane.scale * 2.6f };
    Vector3 wingB = Vector3{ plane.position.x - plane.scale * 0.2f, plane.position.y, plane.position.z + plane.scale * 2.6f };
    Vector3 tailA = Vector3{ tail.x, tail.y + plane.scale * 1.1f, tail.z - plane.scale * 0.8f };
    Vector3 tailB = Vector3{ tail.x, tail.y + plane.scale * 1.1f, tail.z + plane.scale * 0.8f };
    
    float dist = Vector3Distance(toRaylib(gCamPos), center);
    Color cFuse = GdiToRaylibColor(applyFog(plane.fuselage, dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    Color cWing = GdiToRaylibColor(applyFog(plane.wing, dist, RGB(skyColor.r, skyColor.g, skyColor.b)));

    DrawCylinderEx(tail, nose, plane.scale * 0.25f, plane.scale * 0.15f, 8, cFuse);
    DrawCylinderEx(wingA, wingB, plane.scale * 0.12f, plane.scale * 0.12f, 6, cWing);
    DrawCylinderEx(tailA, tailB, plane.scale * 0.08f, plane.scale * 0.08f, 6, cWing);
}

static void drawTree3D(const Tree& t, Color skyColor) {
    float swayX = std::sin(gGame.time * 1.5f + t.position.x * 0.2f) * 0.4f;
    float swayZ = std::cos(gGame.time * 1.1f + t.position.x * 0.15f) * 0.3f;
    
    Vector3 basePos = Vector3{ t.position.x, t.position.y, t.position.z };
    Vector3 topPos = Vector3{ t.position.x + swayX, t.position.y + t.height, t.position.z + swayZ };
    
    float dist = Vector3Distance(toRaylib(gCamPos), basePos);
    Color cTrunk = GdiToRaylibColor(applyFog(t.trunkColor, dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    Color cLeaf = GdiToRaylibColor(applyFog(t.leafColor, dist, RGB(skyColor.r, skyColor.g, skyColor.b)));

    DrawCylinderEx(basePos, topPos, t.trunkWidth, t.trunkWidth * 0.7f, 8, cTrunk);
    DrawSphere(topPos, t.canopyRadius, cLeaf);
    DrawSphere(Vector3{topPos.x - 0.5f, topPos.y + 0.3f, topPos.z}, t.canopyRadius * 0.7f, cLeaf);
    DrawSphere(Vector3{topPos.x + 0.5f, topPos.y - 0.2f, topPos.z + 0.4f}, t.canopyRadius * 0.7f, cLeaf);
}

static void drawDragon3D(const Dragon& d, Color skyColor) {
    if (!d.active) return;
    Vector3 center = Vector3{ d.position.x, d.position.y, d.position.z };
    
    float dist = Vector3Distance(toRaylib(gCamPos), center);
    Color cBody = GdiToRaylibColor(applyFog(RGB(160, 20, 40), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    Color cWing = GdiToRaylibColor(applyFog(RGB(220, 60, 20), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    Color cHead = GdiToRaylibColor(applyFog(RGB(120, 10, 30), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));

    DrawSphere(center, 1.4f, cBody);
    
    Vector3 headPos = Vector3{ d.position.x + 3.2f, d.position.y + 0.4f, d.position.z };
    DrawCylinderEx(center, headPos, 0.4f, 0.25f, 8, cHead);
    DrawSphere(headPos, 0.7f, cHead);
    
    float flap = std::sin(d.flapPhase) * 3.5f;
    Vector3 wingLeftTip = Vector3{ d.position.x - 0.5f, d.position.y + flap, d.position.z - 5.5f };
    Vector3 wingRightTip = Vector3{ d.position.x - 0.5f, d.position.y + flap, d.position.z + 5.5f };
    
    DrawTriangle3D(center, Vector3{center.x - 1.0f, center.y, center.z}, wingLeftTip, cWing);
    DrawTriangle3D(center, wingRightTip, Vector3{center.x - 1.0f, center.y, center.z}, cWing);
    
    if (d.fireTimer > 2.0f && d.fireTimer < 2.8f) {
        DrawSphere(headPos, 1.2f, ORANGE);
    }
}

static void drawCitizen3D(const Citizen& c, Color skyColor) {
    float bobOffset = sinf(c.bob) * 0.2f;
    Vector3 pos = Vector3{ c.position.x, c.position.y + 1.0f + bobOffset, c.position.z };
    
    float dist = Vector3Distance(toRaylib(gCamPos), pos);
    Color cCit = GdiToRaylibColor(applyFog(c.outfitCol, dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    Color hCit = GdiToRaylibColor(applyFog(c.hairCol, dist, RGB(skyColor.r, skyColor.g, skyColor.b)));

    DrawCylinder(pos, 0.22f, 0.22f, 1.2f, 8, cCit);
    DrawSphere(Vector3{pos.x, pos.y + 0.8f, pos.z}, 0.28f, hCit);

    // Cheering animation: waving arms
    if (std::fabs(sinf(c.bob)) > 0.7f) {
        DrawLine3D(pos, Vector3{pos.x, pos.y + 0.5f, pos.z - 0.5f}, BLACK);
        DrawLine3D(pos, Vector3{pos.x, pos.y + 0.5f, pos.z + 0.5f}, BLACK);
    }
}

static void drawPowerUp3D(const PowerUp& p, Color skyColor) {
    if (p.collected) return;
    Vector3 pos = Vector3{ p.position.x, p.position.y + 0.5f * std::sin(gGame.time * 4.0f), p.position.z };
    COLORREF color = p.type == "speedboost" ? rgb(255, 100, 100) : rgb(100, 150, 255);
    
    float dist = Vector3Distance(toRaylib(gCamPos), pos);
    Color cPower = GdiToRaylibColor(applyFog(color, dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    
    DrawSphere(pos, 0.6f, cPower);
    DrawSphere(pos, 0.4f, WHITE);
}

static void drawEnergyDrink3D(const EnergyDrink& ed, Color skyColor) {
    if (ed.collected) return;
    Vector3 pos = Vector3{ ed.position.x, ed.position.y + 0.3f * std::sin(gGame.time * 3.0f), ed.position.z };
    
    float dist = Vector3Distance(toRaylib(gCamPos), pos);
    Color cDrink = GdiToRaylibColor(applyFog(rgb(255,60,60), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    
    DrawCube(pos, 0.35f, 0.70f, 0.35f, cDrink);
    DrawSphere(Vector3{pos.x, pos.y + 0.4f, pos.z}, 0.18f, GdiToRaylibColor(applyFog(rgb(255,180,100), dist, RGB(skyColor.r, skyColor.g, skyColor.b))));
}

static void drawPlayfieldGuides3D() {
    const float lanes[] = {-6.0f, 0.0f, 6.0f};
    float centerX = (gGame.naya.position.x + gGame.sol.position.x) * 0.5f;
    float minVisibleX = centerX - 80.0f;
    float maxVisibleX = centerX + 155.0f;

    for (size_t i = 0; i < gBuildings.size(); ++i) {
        const Building& b = gBuildings[i];
        float minX = b.x - b.width * 0.5f;
        float maxX = b.x + b.width * 0.5f;
        if (maxX < minVisibleX || minX > maxVisibleX) continue;

        float minZ = b.z - b.depth * 0.5f;
        float maxZ = b.z + b.depth * 0.5f;
        float y = b.top + 0.10f;
        
        for (int lane = 0; lane < 3; ++lane) {
            float z = lanes[lane];
            if (z > minZ + 0.6f && z < maxZ - 0.6f) {
                DrawLine3D(Vector3{minX + 1.2f, y + 0.02f, z}, Vector3{maxX - 1.2f, y + 0.02f, z}, Color{85, 125, 155, 180});
            }
        }
    }

    for (size_t i = 0; i < gCheckpoints.size(); ++i) {
        float x = gCheckpoints[i].x;
        if (x < minVisibleX || x > maxVisibleX) continue;
        float top = 0.0f;
        if (!roofAt(x, 0.0f, top)) top = 0.0f;
        Color color = ((int)i == gGame.checkpoint) ? Color{255, 230, 120, 255} : Color{75, 220, 230, 255};
        DrawCylinderEx(Vector3{x, top + 0.2f, -8.5f}, Vector3{x, top + 8.0f, -8.5f}, 0.12f, 0.12f, 8, color);
        DrawCylinderEx(Vector3{x, top + 0.2f, 8.5f}, Vector3{x, top + 8.0f, 8.5f}, 0.12f, 0.12f, 8, color);
        DrawLine3D(Vector3{x, top + 7.4f, -8.5f}, Vector3{x, top + 7.4f, 8.5f}, color);
    }
}

static void drawWindIndicator2D(int x, int y) {
    DrawCircle(x, y, 30, Color{20, 25, 35, 200});
    DrawCircleLines(x, y, 30, Color{100, 150, 255, 180});
    
    float ang = (gGame.windDir > 0) ? 0.0f : PI;
    Vector2 end = { (float)x + cosf(ang) * gGame.windSpeed * 2.0f, (float)y + sinf(ang) * gGame.windSpeed * 2.0f };
    DrawLineEx(Vector2{(float)x, (float)y}, end, 3.0f, SKYBLUE);
    DrawText("WIND", x - 15, y + 35, 10, WHITE);
}

static void drawMinimap2D(int x, int y, int w, int h) {
    DrawRectangle(x, y, w, h, Color{10, 15, 25, 180});
    DrawRectangleLines(x, y, w, h, Color{50, 80, 120, 255});
    
    float levelW = LEVEL_DEFS[gGame.currentSeason][gGame.currentLevel].finishX;
    float scale = (float)w / levelW;
    
    // Course outline
    for (const auto& b : gBuildings) {
        DrawRectangle(x + (int)((b.x - b.width*0.5f) * scale), y + h - 20, (int)(b.width * scale), 15, Color{40, 60, 90, 150});
    }
    
    // Checkpoint markers
    for (const auto& cp : gCheckpoints) {
        DrawRectangle(x + (int)(cp.x * scale), y, 2, h, Color{255, 255, 0, 100});
    }
    
    // Runner positions
    int nx = x + (int)(gGame.naya.position.x * scale);
    int sx = x + (int)(gGame.sol.position.x * scale);
    DrawCircle(nx, y + h/2 - 5, 4, PINK);
    DrawCircle(sx, y + h/2 + 5, 4, SKYBLUE);
}

static void drawSyncTether3D(Color tetherCol) {
    if (gGame.sync < 100.0f) return;
    
    Vector3 posA = Vector3{ gGame.naya.position.x, gGame.naya.position.y + 1.3f, gGame.naya.position.z };
    Vector3 posB = Vector3{ gGame.sol.position.x, gGame.sol.position.y + 1.3f, gGame.sol.position.z };

    DrawLine3D(posA, posB, tetherCol);
    for (int i = 0; i < 5; i++) {
        float t = std::fmod((float)i * 0.2f + gGame.time * 0.8f, 1.0f);
        Vector3 node = Vector3Lerp(posA, posB, t);
        DrawSphere(node, 0.18f, WHITE);
    }
}

static void drawAnalysisDashboard2D() {
    if (!keyDown(VK_F3)) return;
    
    int x = gWidth - 320, y = 120;
    DrawRectangle(x, y, 300, 200, Color{10, 10, 15, 220});
    DrawRectangleLines(x, y, 300, 200, SKYBLUE);
    
    DrawText("NEURAL SYSTEM ANALYSIS", x + 15, y + 15, 16, SKYBLUE);
    DrawLine(x + 15, y + 35, x + 285, y + 35, GRAY);
    
    char buf[128];
    sprintf(buf, "FRAME RATE: %.1f FPS", gGame.analysis.fps);
    DrawText(buf, x + 20, y + 50, 14, gGame.analysis.fps < 30 ? RED : LIME);
    
    sprintf(buf, "RENDER LATENCY: %.2f ms", gGame.analysis.frameTime);
    DrawText(buf, x + 20, y + 75, 14, WHITE);
    
    sprintf(buf, "WORLD GEOMETRY: %d units", gGame.analysis.buildingCount);
    DrawText(buf, x + 20, y + 100, 14, LIGHTGRAY);
    
    sprintf(buf, "ACTIVE PARTICLES: %d", gGame.analysis.particleCount);
    DrawText(buf, x + 20, y + 125, 14, LIGHTGRAY);
    
    sprintf(buf, "ENGINE STATUS: %s", gGame.analysis.loadStatus.c_str());
    DrawText(buf, x + 20, y + 160, 16, GOLD);
}

// ============================================================================
// HUD & MENU DRAWING
// ============================================================================
static void DrawTextShadowRaylib(const char* text, int x, int y, int size, Color color) {
    DrawText(text, x + 2, y + 2, size, BLACK);
    DrawText(text, x, y, size, color);
}

static void drawStatusBarRaylib(int x, int y, int w, int h, float value, Color color) {
    DrawRectangle(x, y, w, h, Color{15, 20, 32, 255});
    int innerW = std::max(0, w - 4);
    int fillW = (int)clampf((value / 100.0f) * (float)innerW, 0.0f, (float)innerW);
    DrawRectangle(x + 2, y + 2, fillW, h - 4, color);
    DrawRectangleLines(x, y, w, h, Color{100, 120, 170, 255});
}

static void drawSkillTree2D() {
    DrawRectangle(0, 0, gWidth, gHeight, Color{10, 15, 25, 255});
    for (int x = 0; x < gWidth; x += 60) DrawLine(x, 0, x, gHeight, Color{30, 40, 60, 80});
    for (int y = 0; y < gHeight; y += 60) DrawLine(0, y, gWidth, y, Color{30, 40, 60, 80});

    DrawTextShadowRaylib("NEURAL LINK & SKILL ENHANCEMENT", 50, 40, 36, WHITE);
    
    char tokensTxt[64];
    sprintf(tokensTxt, "AVAILABLE NEON TOKENS: %d", gGame.tokens);
    DrawTextShadowRaylib(tokensTxt, 50, 90, 24, GOLD);

    const char* statNames[] = { "VELOCITY MOD", "ENDURANCE RECOVERY", "FLOW COGNITION", "SYNC RESONANCE" };
    Color charCols[] = { PINK, SKYBLUE };

    for (int r = 0; r < 2; r++) {
        int startX = 100 + r * 580;
        int startY = 160;
        
        DrawTextShadowRaylib(r == 0 ? "NAYA" : "SOL", startX, startY, 28, charCols[r]);
        
        for (int s = 0; s < 4; s++) {
            int y = startY + 60 + s * 95;
            bool isSelected = (gGame.menuSelectedCharacter == r && gGame.menuSkillSelectedStat == s);
            
            if (isSelected) {
                DrawRectangle(startX - 15, y - 10, 480, 80, Color{40, 55, 90, 180});
                DrawRectangleLines(startX - 15, y - 10, 480, 80, charCols[r]);
            }

            DrawText(statNames[s], startX, y, 17, Color{200, 210, 230, 255});
            
            int level = gGame.upgrades[r][s];
            for (int i = 0; i < 5; i++) {
                Color slotCol = (i < level) ? charCols[r] : Color{35, 38, 50, 255};
                DrawRectangle(startX + (i * 45), y + 35, 38, 18, slotCol);
                DrawRectangleLines(startX + (i * 45), y + 35, 38, 18, Color{70, 80, 100, 255});
            }
            
            if (level < 5) {
                int cost = (level + 1) * 2;
                char costTxt[16];
                sprintf(costTxt, "COST: %d", cost);
                DrawText(costTxt, startX + 240, y + 36, 17, gGame.tokens >= cost ? GOLD : Color{80,80,80,255});
            } else {
                DrawText("MAX LEVEL", startX + 240, y + 36, 17, LIME);
            }
        }
    }
    
    DrawTextShadowRaylib("W/S: Navigate Stats   A/D: Swap Runner   ENTER: Upgrade   ESC: Exit", 50, gHeight - 50, 19, Color{150, 160, 180, 255});
}

static void drawCharacterSelect2D() {
    DrawRectangle(0, 0, gWidth, gHeight, Color{10, 12, 18, 255});
    
    // Grid background
    for (int x = 0; x < gWidth; x += 50) DrawLine(x, 0, x, gHeight, Color{30, 40, 60, 100});
    for (int y = 0; y < gHeight; y += 50) DrawLine(0, y, gWidth, y, Color{30, 40, 60, 100});

    DrawTextShadowRaylib("CHARACTER DOSSIER & RESONANCE", 50, 40, 36, WHITE);
    
    int cardW = 540;
    int cardH = 500;
    int spacing = 60;
    int startX = (gWidth - (cardW * 2 + spacing)) / 2;
    int startY = 140;

    auto drawCharCard = [&](int index, const char* name, const char* role, const char* ability, const char* lore, int speed, int prec, int stam, int focus, Color theme) {
        int x = startX + index * (cardW + spacing);
        bool selected = (gGame.menuSelectedCharacter == index);
        
        Color bg = selected ? Color{25, 30, 45, 255} : Color{18, 20, 26, 255};
        Color border = selected ? theme : Color{50, 55, 70, 255};
        
        DrawRectangleRounded(Rectangle{(float)x, (float)startY, (float)cardW, (float)cardH}, 0.04f, 8, bg);
        DrawRectangleRoundedLines(Rectangle{(float)x, (float)startY, (float)cardW, (float)cardH}, 0.04f, 8, 3.0f, border);
        
        DrawTextShadowRaylib(name, x + 30, startY + 30, 32, WHITE);
        DrawTextShadowRaylib(role, x + 30, startY + 75, 18, theme);
        DrawTextShadowRaylib(("Ability: " + std::string(ability)).c_str(), x + 30, startY + 105, 18, Color{180, 200, 220, 255});
        
        // Stats
        int statY = startY + 150;
        auto drawStat = [&](const char* label, int val, int sy) {
            DrawText(label, x + 30, sy, 15, Color{160, 170, 190, 255});
            DrawRectangle(x + 130, sy + 4, 370, 10, Color{10, 10, 15, 255});
            DrawRectangle(x + 132, sy + 6, (int)(366 * (val/100.0f)), 6, theme);
        };
        drawStat("VELOCITY", speed, statY);
        drawStat("PRECISION", prec, statY + 25);
        drawStat("STAMINA", stam, statY + 50);
        drawStat("FLOW SENSE", focus, statY + 75);

        // Lore
        DrawRectangle(x + 30, startY + 255, cardW - 60, 1, Color{60, 70, 90, 255});
        DrawText("LOG_DATA_RECOVERY:", x + 30, startY + 270, 16, theme);
        
        std::string loreStr = lore;
        int loreY = startY + 300;
        int charLimit = 55;
        for (size_t i = 0; i < loreStr.size(); i += charLimit) {
            std::string line = loreStr.substr(i, charLimit);
            DrawText(line.c_str(), x + 30, loreY, 17, Color{220, 230, 240, 255});
            loreY += 22;
        }

        if (selected) {
            float pulse = std::sin((float)GetTime() * 8.0f) * 0.5f + 0.5f;
            DrawTextShadowRaylib(">>> DEPLOY AS LEAD <<<", x + cardW/2 - 110, startY + cardH + 30, 22, GdiToRaylibColor(lerpColor(RGB(theme.r, theme.g, theme.b), RGB(255,255,255), pulse)));
        }
    };

    drawCharCard(0, "NAYA", "SPEED RUNNER", "Vault Boost", 
        "Born in the neon shadows of the Low Sector, Naya turned to rooftop racing to fund her family's escape. She views gravity as a suggestion rather than a law. Her momentum-based style is the core of the duet.", 
        95, 60, 70, 65, PINK);

    drawCharCard(1, "SOL", "PRECISION RUNNER", "Anchor Step", 
        "A disgraced urban engineer who discovered a passion for the edges of the sky. Sol uses his knowledge of structural geometry to find the most efficient paths. He provides the stability Naya needs.", 
        65, 90, 85, 95, SKYBLUE);

    DrawTextShadowRaylib("A/D or LEFT/RIGHT: Pick Lead    ENTER: Proceed to Level Select    ESC: Back", 50, gHeight - 50, 20, Color{150, 150, 160, 255});
}

static void drawCustomizationMenu2D() {
    Runner& r = gGame.naya;

    DrawRectangleRounded(Rectangle{40, 40, 500, 620}, 0.03f, 8, Color{28, 28, 35, 255});
    DrawRectangleRounded(Rectangle{600, 40, 640, 620}, 0.03f, 8, Color{22, 22, 28, 255});

    DrawTextShadowRaylib("NAYA CUSTOMIZATION", 70, 60, 34, WHITE);

    const char* labels[] = {"Body", "Hair Style", "Hair Color", "Outfit", "Suit Color"};
    const char* values[] = {BODY_NAMES[r.bodyType], HAIR_NAMES[r.hairStyle], COLOR_NAMES[r.hairColor], OUTFIT_NAMES[r.outfitStyle], COLOR_NAMES[r.outfitColor]};

    int baseY = 160;
    for (int i = 0; i < 5; i++) {
        int y = baseY + i * 90;
        bool selected = (i == gCustomize.selectedIndex);

        if (selected) {
            DrawRectangleRounded(Rectangle{55, (float)(y - 10), 460, 70}, 0.2f, 8, GdiToRaylibColor(shade(getPresetColor(r.outfitColor), 0.5f)));
        }

        DrawTextShadowRaylib(labels[i], 80, y, 26, selected ? WHITE : Color{150, 150, 150, 255});
        DrawTextShadowRaylib(values[i], 300, y, 26, selected ? YELLOW : Color{200, 200, 200, 255});

        if (i == 2 || i == 4) {
            COLORREF swatch = (i == 2) ? getPresetColor(r.hairColor) : getPresetColor(r.outfitColor);
            DrawCircle(460, y + 20, 14, GdiToRaylibColor(swatch));
        }
    }

    DrawTextShadowRaylib("W/S / UP/DOWN : Navigate", 80, 590, 20, Color{180, 180, 180, 255});
    DrawTextShadowRaylib("A/D / L/R : Change Option", 80, 620, 20, Color{180, 180, 180, 255});
    DrawTextShadowRaylib("ENTER/ESC : Save & Return", 80, 650, 20, WHITE);

    DrawTextShadowRaylib("LIVE PREVIEW", 840, 70, 30, WHITE);
}

static void drawLevelSelect2D() {
    DrawRectangle(0, 0, gWidth, gHeight, Color{12, 14, 20, 255});
    
    // Grid Lines background
    for (int x = 0; x < gWidth; x += 40) {
        DrawLine(x, 0, x, gHeight, Color{25, 30, 45, 100});
    }
    for (int y = 0; y < gHeight; y += 40) {
        DrawLine(0, y, gWidth, y, Color{25, 30, 45, 100});
    }

    DrawTextShadowRaylib("SELECT MISSION", 50, 40, 38, WHITE);
    
    std::string s1_status = gGame.menuSelectedSeason == 0 ? "> S1: ROOFTOP RUNS <" : "  S1: ROOFTOP RUNS  ";
    std::string s2_status = isSeasonUnlocked(1) ? (gGame.menuSelectedSeason == 1 ? "> S2: PINNACLE SUMMIT <" : "  S2: PINNACLE SUMMIT  ") : "S2: [LOCKED]";
    std::string s3_status = isSeasonUnlocked(2) ? (gGame.menuSelectedSeason == 2 ? "> S3: INDUSTRIAL ECLIPSE <" : "  S3: INDUSTRIAL ECLIPSE  ") : "S3: [LOCKED]";
    
    DrawTextShadowRaylib(s1_status.c_str(), 50, 110, 18, (gGame.menuSelectedSeason == 0 ? SKYBLUE : GRAY));
    DrawTextShadowRaylib(s2_status.c_str(), 350, 110, 18, (gGame.menuSelectedSeason == 1 ? VIOLET : GRAY));
    DrawTextShadowRaylib(s3_status.c_str(), 650, 110, 18, (gGame.menuSelectedSeason == 2 ? GOLD : GRAY));
    
    DrawLine(50, 150, gWidth - 50, 150, Color{40, 50, 70, 255});
    
    int listX = 50;
    int listY = 170;
    int listW = 500;
    int itemH = 46;
    
    for (int i = 0; i < 10; ++i) {
        int y = listY + i * (itemH + 6);
        bool isSelected = (i == gGame.menuSelectedLevel);
        
        bool isUnlocked = isSeasonUnlocked(gGame.menuSelectedSeason);
        if (isUnlocked && i > 0) {
            isUnlocked = gGame.levelCompleted[gGame.menuSelectedSeason][i - 1];
        }
        
        bool isDone = gGame.levelCompleted[gGame.menuSelectedSeason][i];
        bool isTaskDone = gGame.taskCompleted[gGame.menuSelectedSeason][i];
        
        Color itemBg = isSelected ? Color{25, 35, 55, 255} : Color{18, 20, 26, 255};
        Color itemBorder = isSelected ? GdiToRaylibColor(LEVEL_DEFS[gGame.menuSelectedSeason][i].themeColor) : Color{35, 40, 50, 255};
        
        DrawRectangleRounded(Rectangle{(float)listX, (float)y, (float)listW, (float)itemH}, 0.2f, 8, itemBg);
        DrawRectangleRoundedLines(Rectangle{(float)listX, (float)y, (float)listW, (float)itemH}, 0.2f, 8, 2.0f, itemBorder);
        
        std::string lvlNum = (i < 9 ? "0" : "") + std::to_string(i + 1) + ". ";
        std::string lvlName = LEVEL_DEFS[gGame.menuSelectedSeason][i].name;
        
        Color textCol = isUnlocked ? (isSelected ? WHITE : Color{180, 200, 220, 255}) : Color{80, 90, 100, 255};
        DrawTextShadowRaylib((lvlNum + lvlName).c_str(), listX + 15, y + 10, 20, textCol);
        
        if (!isUnlocked) {
            DrawTextShadowRaylib("LOCKED", listX + listW - 100, y + 10, 18, RED);
        } else {
            if (isTaskDone) {
                DrawTextShadowRaylib("TASK OK", listX + listW - 110, y + 10, 18, GOLD);
            } else if (isDone) {
                DrawTextShadowRaylib("DONE", listX + listW - 90, y + 10, 18, LIME);
            } else {
                DrawTextShadowRaylib("READY", listX + listW - 90, y + 10, 18, SKYBLUE);
            }
        }
    }
    
    int cardX = 580;
    int cardY = 170;
    int cardW = gWidth - cardX - 50;
    int cardH = 470;
    
    DrawRectangleRounded({(float)cardX, (float)cardY, (float)cardW, (float)cardH}, 0.03f, 8, Color{20, 23, 30, 255});
    DrawRectangleRoundedLines({(float)cardX, (float)cardY, (float)cardW, (float)cardH}, 0.03f, 8, 3.0f, GdiToRaylibColor(LEVEL_DEFS[gGame.menuSelectedSeason][gGame.menuSelectedLevel].themeColor));
    
    const LevelDef& selLvl = LEVEL_DEFS[gGame.menuSelectedSeason][gGame.menuSelectedLevel];
    
    DrawTextShadowRaylib(selLvl.name.c_str(), cardX + 30, cardY + 30, 26, WHITE);
    
    char distText[64];
    sprintf(distText, "MISSION LENGTH: %.0f METERS", selLvl.finishX);
    DrawTextShadowRaylib(distText, cardX + 30, cardY + 80, 18, Color{180, 200, 220, 255});
    
    int boxY = cardY + 130;
    int boxH = 180;
    DrawRectangleRounded({(float)(cardX + 20), (float)boxY, (float)(cardW - 40), (float)boxH}, 0.06f, 8, Color{14, 16, 21, 255});
    DrawLine(cardX + 30, boxY + 35, cardX + cardW - 30, boxY + 35, Color{40, 50, 70, 255});
    
    DrawTextShadowRaylib("SYSTEM GOAL & OBJECTIVE", cardX + 40, boxY + 10, 18, GOLD);
    DrawTextShadowRaylib(selLvl.taskDesc.c_str(), cardX + 40, boxY + 55, 20, Color{240, 240, 255, 255});
    
    bool isSelLvlUnlocked = isSeasonUnlocked(gGame.menuSelectedSeason);
    if (isSelLvlUnlocked && gGame.menuSelectedLevel > 0) {
        isSelLvlUnlocked = gGame.levelCompleted[gGame.menuSelectedSeason][gGame.menuSelectedLevel - 1];
    }
    
    if (!isSelLvlUnlocked || selLvl.name == "") {
        DrawTextShadowRaylib("MISSION STATUS: LOCKING ACTIVE", cardX + 40, boxY + 120, 18, RED);
    } else {
        bool isTaskDone = gGame.taskCompleted[gGame.menuSelectedSeason][gGame.menuSelectedLevel];
        if (isTaskDone) {
            DrawTextShadowRaylib("OBJECTIVE STATUS: COMPLETED", cardX + 40, boxY + 120, 18, LIME);
        } else {
            DrawTextShadowRaylib("OBJECTIVE STATUS: PENDING", cardX + 40, boxY + 120, 18, GOLD);
        }
    }
    
    int launchY = cardY + 350;
    if (!isSelLvlUnlocked) {
        DrawTextShadowRaylib("?? MISSION ENVELOPE SECURED", cardX + 30, launchY, 22, Color{180, 80, 80, 255});
        DrawTextShadowRaylib("Complete all prior levels/tasks to authorize launch.", cardX + 30, launchY + 40, 18, Color{140, 140, 150, 255});
    } else {
        float pulse = std::sin(gGame.time * 6.0f) * 0.5f + 0.5f;
        Color launchCol = GdiToRaylibColor(lerpColor(RGB(255, 255, 0), RGB(255, 250, 180), pulse));
        DrawTextShadowRaylib("PRESS ENTER TO LAUNCH MISSION", cardX + 30, launchY, 22, launchCol);
        DrawTextShadowRaylib("Rooftops are clear for immediate deployment.", cardX + 30, launchY + 40, 18, Color{140, 180, 160, 255});
    }
    
    DrawTextShadowRaylib("W/S or UP/DOWN: Select Level   A/D or LEFT/RIGHT: Toggle Season   ESC: Back", 50, 660, 18, Color{150, 150, 160, 255});
}

static void drawSpeedLines2D(float flow) {
    if (flow < 1.2f) return;
    int count = (int)((flow - 1.0f) * 15.0f);
    for (int i = 0; i < count; i++) {
        int x = rand() % gWidth;
        int y = rand() % gHeight;
        int len = rand() % 60 + 30;
        DrawLine(x, y, x + len, y, Color{220, 240, 255, 120});
    }
}

// ============================================================================
// MAIN RENDER PASS
// ============================================================================
static void render() {
    float skyAngle = gGame.time * 0.05f;
    float sunY = std::cos(skyAngle);
    float sunX = std::sin(skyAngle);
    float dayFactor = clampf(sunY + 0.2f, 0.0f, 1.0f);
    float horizonGlow = std::pow(1.0f - std::abs(sunY), 4.0f);
    
    COLORREF dayTop = RGB(60, 140, 240); COLORREF dayBot = RGB(160, 210, 255);
    COLORREF nightTop = RGB(2, 2, 8); COLORREF nightBot = RGB(10, 10, 30);
    COLORREF glowBot = (sunX > 0) ? RGB(255, 100, 50) : RGB(255, 200, 150);
    COLORREF glowTop = (sunX > 0) ? RGB(60, 40, 100) : RGB(80, 100, 180);

    COLORREF curTop = lerpColor(nightTop, dayTop, dayFactor);
    COLORREF curBot = lerpColor(nightBot, dayBot, dayFactor);
    curTop = lerpColor(curTop, glowTop, horizonGlow);
    curBot = lerpColor(curBot, glowBot, horizonGlow);

    if (gLightningFlash > 0.01f) {
        float intensity = clampf(gLightningFlash / 0.38f, 0.0f, 1.0f);
        curTop = lerpColor(curTop, RGB(255, 255, 255), intensity);
        curBot = lerpColor(curBot, RGB(200, 220, 255), intensity);
    }

    Color skyTopColor = GdiToRaylibColor(curTop);
    Color skyBotColor = GdiToRaylibColor(curBot);

    // =====================================================
    // 3D VIEWPORT RENDERING (RENDER TO BUFFER)
    // =====================================================
    BeginTextureMode(gScreenTarget);
    ClearBackground(BLACK);

    // Draw sky gradient in background of the target texture
    DrawRectangleGradientV(0, 0, gWidth, gHeight, skyTopColor, skyBotColor);

    GameCamera gcam = makeCamera();
    static GameCamera lastCamera = gcam;
    float camLerp = (gGame.isFPSMode && gGame.phase == Phase::Running) ? 0.85f : 0.10f;
    gcam.position = lerpVec(lastCamera.position, gcam.position, camLerp);
    gcam.target = lerpVec(lastCamera.target, gcam.target, camLerp);
    gcam.focal = lerpf(lastCamera.focal, gcam.focal, camLerp);

    if (gGame.screenShake > 0.01f) {
        gcam.position.x += ((float)(rand() % 100) / 50.0f - 1.0f) * gGame.screenShake * 6.0f;
        gcam.position.y += ((float)(rand() % 100) / 50.0f - 1.0f) * gGame.screenShake * 6.0f;
    }
    lastCamera = gcam;

    Camera3D camera = { 0 };
    camera.position = Vector3{ gcam.position.x, gcam.position.y, gcam.position.z };
    camera.target = Vector3{ gcam.target.x, gcam.target.y, gcam.target.z };
    camera.up = Vector3{ gcam.up.x, gcam.up.y, gcam.up.z };
    camera.fovy = 2.0f * atanf((float)gHeight / (2.0f * gcam.focal)) * (180.0f / PI);
    camera.projection = CAMERA_PERSPECTIVE;

    BeginMode3D(camera);

    // Set shaders uniforms
    BeginShaderMode(gCelShader);
    Vector3 lightDir = { sunX, (sunY > 0 ? sunY : -sunY), -0.3f };
    lightDir = Vector3Normalize(lightDir); // Normalize light direction
    float beatIntensity = getBeatIntensity();
    Vector3 viewPos = { camera.position.x, camera.position.y, camera.position.z };
    float wetVal = (gGame.currentSeason == 1) ? gGame.weatherIntensity : 0.0f;

    SetShaderValue(gCelShader, GetShaderLocation(gCelShader, "lightDir"), &lightDir, SHADER_UNIFORM_VEC3);
    SetShaderValue(gCelShader, GetShaderLocation(gCelShader, "viewPos"), &viewPos, SHADER_UNIFORM_VEC3);
    SetShaderValue(gCelShader, GetShaderLocation(gCelShader, "wetFactor"), &wetVal, SHADER_UNIFORM_FLOAT);

    // Render 3D backdrops (city skyline) and set building texture type
     SetShaderValue(gCelShader, gBuildingTextureTypeLoc, &gBackdrop[0].textureType, SHADER_UNIFORM_INT);
        for (const auto& b : gBackdrop) drawBuilding3D(b, true, skyBotColor, dayFactor, beatIntensity, sunX, sunY);

    if (gGame.gtaMode) {
        Runner& camLead = gGame.lead == 0 ? gGame.naya : gGame.sol;
        drawStreet3D(camLead.position);
        drawMissionObjective3D();

        // Tuning Garage Pillar
        Vector3 sp = toRaylib(gGame.carShopPos);
        float pulse = sinf(GetTime() * 4.0f) * 0.5f + 0.5f;
        DrawCylinderEx(Vector3{sp.x, sp.y + 15.0f, sp.z}, Vector3{sp.x, sp.y + 0.5f, sp.z}, 1.2f, 1.2f, 16, Fade(LIME, 0.3f * pulse));
        DrawCircle3D(sp, 8.0f, Vector3{1,0,0}, 90.0f, Fade(LIME, 0.4f));

        for (size_t i = 0; i < gTrafficCars.size(); i++) drawStreetVehicle3D(gTrafficCars[i]);
        for (size_t i = 0; i < gStreetVehicles.size(); i++) {
            if (gGame.inVehicle && (int)i == gGame.vehicleIndex) continue;
            drawStreetVehicle3D(gStreetVehicles[i]);
        }
    }
    
    // Render 3D playfield buildings

    
    // Render 3D playfield buildings
    for (const auto& b : gBuildings) {
        SetShaderValue(gCelShader, gBuildingTextureTypeLoc, &b.textureType, SHADER_UNIFORM_INT);
        drawBuilding3D(b, false, skyBotColor, dayFactor, beatIntensity, sunX, sunY);
    }

    // Render 3D obstacles & moving platforms
    for (const auto& obs : gObstacles) drawObstacle3D(obs, skyBotColor, dayFactor, beatIntensity, sunX, sunY);
    for (const auto& p : gMovingPlatforms) drawMovingPlatform3D(p, skyBotColor, dayFactor, beatIntensity, sunX, sunY);

    // Render rooftop details
    for (const auto& detail : gRooftopDetails) drawRooftopDetail3D(detail, skyBotColor);

    // Render bird flocks
    for (const auto& bird : gBirds) drawBird3D(bird, skyBotColor);
    
    // Render trees
    for (const auto& t : gTrees) drawTree3D(t, skyBotColor);

    // Render dragons & security drones
    for (const auto& dragon : gDragons) drawDragon3D(dragon, skyBotColor);
    for (const auto& drone : gDrones) drawDrone3D(drone, skyBotColor);

    // Render flying cars & jets
    for (const auto& car : gFlyingCars) drawFlyingCar3D(car, skyBotColor);
    for (const auto& plane : gPlanes) drawPlane3D(plane, skyBotColor);

    // Render Puddles (Hydroplaning zones)
    for (const auto& p : gPuddles) {
        float dist = Vector3Distance(toRaylib(gCamPos), toRaylib(p.position));
        Color pCol = GdiToRaylibColor(applyFog(rgb(25, 75, 140), dist, RGB(skyBotColor.r, skyBotColor.g, skyBotColor.b)));
        DrawCircle3D(toRaylib(p.position), p.radius, Vector3{1,0,0}, 90.0f, Fade(pCol, 0.65f));
    }

    // Citizens
    for (const auto& c : gCitizens) drawCitizen3D(c, skyBotColor);

    // Hazards
    for (const auto& h : gHazards) drawHazard3D(h, skyBotColor);

    // Grapple Anchors
    for (const auto& a : gGrappleAnchors) {
        float dist = Vector3Distance(toRaylib(gCamPos), toRaylib(a.position));
        if (dist < 150.0f) {
            DrawSphereWires(toRaylib(a.position), 0.4f, 8, 8, Fade(SKYBLUE, 0.6f));
        }
    }

    // Hack Terminals
    for (const auto& ht : gHackTerminals) drawHackTerminal3D(ht, skyBotColor);

    // Collectibles & powerups
    for (const auto& p : gPowerUps) drawPowerUp3D(p, skyBotColor);
    for (const auto& ed : gEnergyDrinks) drawEnergyDrink3D(ed, skyBotColor);
    for (const auto& t : gTokens) {
        if (!t.collected) {
            float spinAngle = gGame.time * 3.0f;
            Vector3 pos = Vector3{t.position.x, t.position.y + 0.2f * std::sin(gGame.time * 5.0f), t.position.z};
            float dist = Vector3Distance(toRaylib(gCamPos), pos);
            Color tokenCol = GdiToRaylibColor(applyFog(RGB(255, 215, 0), dist, RGB(skyBotColor.r, skyBotColor.g, skyBotColor.b)));
            
            rlPushMatrix();
            rlTranslatef(pos.x, pos.y, pos.z);
            rlRotatef(spinAngle * (180.0f / PI), 0, 1, 0);
            DrawCylinder(Vector3{0, 0, 0}, 0.35f, 0.35f, 0.1f, 16, tokenCol);
            rlPopMatrix();
        }
    }

    // Render general spark particles
    for (const auto& p : gParticles) {
        float dist = Vector3Distance(toRaylib(gCamPos), Vector3{p.position.x, p.position.y, p.position.z});
        Color partCol = GdiToRaylibColor(applyFog(p.color, dist, RGB(skyBotColor.r, skyBotColor.g, skyBotColor.b)));
        DrawSphere(Vector3{p.position.x, p.position.y, p.position.z}, 0.15f * p.life, partCol);
    }

    // Render atmospheric particles (Cherry blossoms & gold dust)
    Runner& lead = gGame.lead == 0 ? gGame.naya : gGame.sol;
    updateAndRenderAtmosphericParticles(GetFrameTime(), Vector3{lead.position.x, lead.position.y, lead.position.z}, skyBotColor);

    // Draw Runners (hidden while driving)
    if (!gGame.inVehicle) {
        if (gGame.isFPSMode && gGame.phase == Phase::Running) {
            Runner& follower = (gGame.lead == 0) ? gGame.sol : gGame.naya;
            drawRunner3D(follower, skyBotColor, sunX, sunY, dayFactor);
        } else {
            if (gGame.naya.position.x < gGame.sol.position.x) {
                drawRunner3D(gGame.naya, skyBotColor, sunX, sunY, dayFactor);
                drawRunner3D(gGame.sol, skyBotColor, sunX, sunY, dayFactor);
            } else {
                drawRunner3D(gGame.sol, skyBotColor, sunX, sunY, dayFactor);
                drawRunner3D(gGame.naya, skyBotColor, sunX, sunY, dayFactor);
            }
        }
    } else if (gGame.vehicleIndex >= 0 && gGame.vehicleIndex < (int)gStreetVehicles.size()) {
        drawStreetVehicle3D(gStreetVehicles[gGame.vehicleIndex]);
    }
    if (gGame.phase == Phase::Running) {
        drawGhostRunner3D(gGame.lead == 0 ? gGame.naya : gGame.sol, skyBotColor, sunX, sunY, dayFactor);
    }

    // Render Flying Kite Guide
    drawKite3D();

    drawPlayfieldGuides3D();
    
     if (gGame.phase == Phase::Ready) {
        float pulse = std::sin(gGame.time * 4.0f) * 0.5f + 0.5f;
        DrawCircle3D(toRaylib(gGame.naya.position), 2.5f, Vector3{1,0,0}, 90.0f, Fade(PINK, 0.4f * pulse));
        DrawCircle3D(toRaylib(gGame.sol.position), 2.5f, Vector3{1,0,0}, 90.0f, Fade(SKYBLUE, 0.4f * pulse));
        DrawCircle3D(toRaylib(gGame.naya.position), 2.8f, Vector3{1,0,0}, 90.0f, Fade(WHITE, 0.2f * pulse));
        DrawCircle3D(toRaylib(gGame.sol.position), 2.8f, Vector3{1,0,0}, 90.0f, Fade(WHITE, 0.2f * pulse));
    }
    // Draw Tether
    COLORREF tetherGdi = isBeatTick() ? RGB(255,255,255) : RGB(0, 255, 255);
    drawSyncTether3D(GdiToRaylibColor(tetherGdi));

    // Render Lightning Bolt Weather Effect
    if (gLightningFlash > 0.25f) {
        Vec3 lp = gLightningPos;
        Color lCol = GdiToRaylibColor(applyFog(RGB(220, 245, 255), 10.0f, RGB(skyBotColor.r, skyBotColor.g, skyBotColor.b)));
        for (int i = 0; i < 7; i++) {
            Vec3 next = {lp.x + (rand() % 12 - 6) * 0.4f, lp.y - 7.5f, lp.z + (rand() % 12 - 6) * 0.4f};
            DrawLine3D(Vector3{lp.x, lp.y, lp.z}, Vector3{next.x, next.y, next.z}, lCol);
            DrawLine3D(Vector3{lp.x, lp.y, lp.z}, Vector3{next.x, next.y, next.z}, WHITE);
            lp = next;
        }
    }

    // Render Rain drops
    Color rainCol = GdiToRaylibColor(applyFog(RGB(130, 150, 200), 50.0f, RGB(skyBotColor.r, skyBotColor.g, skyBotColor.b)));
    for (const auto& drop : gRainDrops) {
        DrawLine3D(Vector3{drop.position.x, drop.position.y, drop.position.z}, 
                   Vector3{drop.position.x, drop.position.y - drop.length, drop.position.z}, rainCol);
    }

    EndShaderMode(); // End Cel Shader

    EndMode3D();
    EndTextureMode();

    // =====================================================
    // POST-PROCESSING SCREEN RENDERING & 2D HUD
    // =====================================================
    BeginDrawing();
    ClearBackground(BLACK);

    // Apply screen space bloom / vignette shader
    BeginShaderMode(gBloomShader);
    float bIntensity = 1.35f;
    float timeVal = (float)GetTime();
    float heatVal = (gGame.currentSeason == 0) ? 0.5f : 0.0f;

    SetShaderValue(gBloomShader, GetShaderLocation(gBloomShader, "bloomIntensity"), &bIntensity, SHADER_UNIFORM_FLOAT);
    SetShaderValue(gBloomShader, GetShaderLocation(gBloomShader, "time"), &timeVal, SHADER_UNIFORM_FLOAT);
    SetShaderValue(gBloomShader, GetShaderLocation(gBloomShader, "heatHaze"), &heatVal, SHADER_UNIFORM_FLOAT);
    DrawTextureRec(gScreenTarget.texture, {0, 0, (float)gWidth, -(float)gHeight}, Vector2{0, 0}, WHITE);
    EndShaderMode();

    if (gGame.phase == Phase::SkillTree) {
        drawSkillTree2D();
        EndDrawing();
        return;
    }

    if (gGame.phase == Phase::CarShop) {
        drawCarShop2D();
        EndDrawing();
        return;
    }

    if (gGame.phase == Phase::WeaponShop) {
        drawWeaponShop2D();
        EndDrawing();
        return;
    }

    if (gGame.phase == Phase::CharacterSelect) {
        drawCharacterSelect2D();
        EndDrawing();
        return;
    }

    if (gGame.phase == Phase::LevelSelect) {
        drawLevelSelect2D();
        EndDrawing();
        return;
    }

    if (gGame.phase == Phase::Customization) {
        drawCustomizationMenu2D();
        
        // Draw 3D Rotating Preview on the right panel
        Camera3D previewCam = { 0 };
        previewCam.position = Vector3{ 0.0f, 1.2f, 3.2f };
        previewCam.target = Vector3{ 0.0f, 0.9f, 0.0f };
        previewCam.up = Vector3{ 0.0f, 1.0f, 0.0f };
        previewCam.fovy = 38.0f;
        previewCam.projection = CAMERA_PERSPECTIVE;
        
        // Define scissor box for rendering inside the right panel
        BeginMode3D(previewCam);
        rlPushMatrix();
        rlRotatef(gGame.naya.previewRotation * (180.0f / PI), 0, 1, 0);
        
        // Render 3D preview runner at (0, 0, 0)
        Runner dummy = gGame.naya;
        dummy.position = {0,0,0};
        drawRunner3D(dummy, GdiToRaylibColor(RGB(22, 22, 28)), 0.0f, 1.0f, 0.5f);
        
        rlPopMatrix();
        EndMode3D();
        
        EndDrawing();
        return;
    }

    drawStoryChoice2D();

    drawSpeedLines2D(gGame.flow);

    // FPS Toggle Button (Top Right HUD)
    int fpsX = gWidth - 360, fpsY = 20, fpsW = 60, fpsH = 45;
    Vector2 mousePos = GetMousePosition();
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) &&
        mousePos.x >= fpsX && mousePos.x <= fpsX + fpsW &&
        mousePos.y >= fpsY && mousePos.y <= fpsY + fpsH) {
        gGame.isFPSMode = !gGame.isFPSMode;
        gGame.message = gGame.isFPSMode ? "ENGAGING NEURAL VIEW" : "TACTICAL SENSORS RESTORED";
        gGame.messageTimer = 1.2f;
    }
    DrawRectangle(fpsX, fpsY, fpsW, fpsH, gGame.isFPSMode ? GOLD : Color{45, 55, 75, 200});
    DrawRectangleLines(fpsX, fpsY, fpsW, fpsH, WHITE);
    DrawText("VIEW", fpsX + 12, fpsY + 15, 14, WHITE);

    drawMinimap2D(gWidth - 220, 20, 200, 80);
    drawWindIndicator2D(gWidth - 280, 50);

    drawAnalysisDashboard2D();

    // 2D Gameplay HUD overlays
    if (gGame.phase == Phase::Running || gGame.phase == Phase::Paused) {
        int panelW = 280;
        int panelH = gGame.openWorldMode ? 290 : 180;
        DrawRectangle(12, 12, panelW, panelH, Color{8, 12, 22, 200});
        DrawRectangleLines(12, 12, panelW, panelH, Color{40, 50, 70, 255});
        
        char syncText[32];
        sprintf(syncText, "SYNC: %.0f%%", gGame.sync);
        DrawTextShadowRaylib(syncText, 24, 22, 20, Color{180, 240, 255, 255});
        drawStatusBarRaylib(24, 44, 256, 14, gGame.sync, Color{70, 180, 255, 255});
        
        if (gGame.flow > 1.05f) {
            sprintf(syncText, "FLOW: x%.1f", gGame.flow);
            DrawTextShadowRaylib(syncText, 24, 62, 20, Color{255, 255, 100, 255});
        }
        
        int hudY = 86;
        std::string leadText = "Lead: " + (gGame.lead == 0 ? gGame.naya.name : gGame.sol.name);
        DrawTextShadowRaylib(leadText.c_str(), 24, hudY, 18, Color{220, 220, 255, 255}); hudY += 22;
        
        sprintf(syncText, "Score: %d", gScore);
        DrawTextShadowRaylib(syncText, 24, hudY, 18, Color{240, 240, 180, 255}); hudY += 22;
        
        if (gGame.syncMultiplier > 1.05f) {
            sprintf(syncText, "SYNC COMBO: x%.1f", gGame.syncMultiplier);
            DrawTextShadowRaylib(syncText, 24, hudY, 16, GOLD);
            hudY += 20;
        }

        if (gGame.openWorldMode) {
            sprintf(syncText, "CASH: $%d", gGame.cash);
            DrawTextShadowRaylib(syncText, 24, hudY, 16, Color{120, 255, 140, 255}); hudY += 20;
            if (gGame.inVehicle && gGame.vehicleIndex >= 0 && gGame.vehicleIndex < (int)gStreetVehicles.size()) {
                sprintf(syncText, "MPH: %.0f", std::fabs(gStreetVehicles[gGame.vehicleIndex].speed) * 2.2f);
                DrawTextShadowRaylib(syncText, 24, hudY, 16, Color{255, 220, 100, 255}); 
                Runner& leadR = gGame.lead == 0 ? gGame.naya : gGame.sol;
                drawStatusBarRaylib(110, hudY + 4, 150, 8, leadR.nitroStamina, Color{255, 100, 0, 255});
                hudY += 20;
            }
            if (gGame.inVehicle && gGame.radioTrackIndex != -1) {
                char radTxt[64];
                sprintf(radTxt, "STATION: %s", gRadioTracks[gGame.radioTrackIndex].name.c_str());
                DrawTextShadowRaylib(radTxt, 24, hudY, 14, SKYBLUE);
                hudY += 18;
            }
            DrawText("WANTED", 24, hudY, 14, GRAY);
            for (int i = 0; i < 5; i++) {
                Color starCol = (i < gGame.wantedLevel) ? RED : Color{40, 40, 55, 200};
                DrawRectangle(85 + i * 18, hudY + 2, 14, 10, starCol);
                DrawRectangleLines(85 + i * 18, hudY + 2, 14, 10, Color{80, 80, 100, 255});
            }
            hudY += 22;
            DrawTextShadowRaylib("F: CAR | SHIFT: TURBO | X/M: PULSE | R: RADIO | V/B: GRAPPLE", 24, hudY, 11, Color{150, 150, 170, 255});
            hudY += 18;

            if (gGame.mission.active) {
                int mY = gHeight - 140;
                DrawRectangle(12, mY, 300, 100, Color{10, 25, 15, 220});
                DrawRectangleLines(12, mY, 300, 100, LIME);
                DrawText("MISSION OBJECTIVE", 24, mY + 10, 16, LIME);
                const char* desc = (gGame.mission.type == MissionType::Delivery) ? "Deliver vehicle to LZ" : "Stay near terminal to hack";
                DrawText(desc, 24, mY + 32, 14, WHITE);
                char timeBuf[32];
                sprintf(timeBuf, "TIME REMAINING: %.0fs", gGame.mission.timer);
                DrawText(timeBuf, 24, mY + 52, 14, gGame.mission.timer < 15.0f ? RED : YELLOW);
                if (gGame.mission.type == MissionType::Hacking) {
                    drawStatusBarRaylib(24, mY + 75, 270, 12, gGame.mission.progress, GOLD);
                }
            }
        }

        DrawTextShadowRaylib(gGame.naya.name.c_str(), 24, hudY, 18, Color{255, 180, 180, 255});
        drawStatusBarRaylib(24, hudY + 18, 256, 12, gGame.naya.stamina, Color{255, 120, 120, 255}); hudY += 36;
        
        char hrText[32];
        sprintf(hrText, "HEART: %.0f BPM", gGame.naya.heartRate);
        DrawTextShadowRaylib(hrText, 24, hudY - 50, 14, (gGame.naya.heartRate > 140) ? RED : WHITE);

        DrawTextShadowRaylib(gGame.sol.name.c_str(), 24, hudY, 18, Color{140, 220, 255, 255});
        drawStatusBarRaylib(24, hudY + 18, 256, 12, gGame.sol.stamina, Color{100, 190, 255, 255});

        if (!gGame.message.empty() && gGame.messageTimer > 0.0f) {
            int messageWidth = MeasureText(gGame.message.c_str(), 24);
            DrawTextShadowRaylib(gGame.message.c_str(), gWidth / 2 - messageWidth / 2, 18, 24, Color{255, 255, 220, 255});
        }

        // Dialogue Chemistry Chat Bubble
        if (gGame.chemistryChat.timer > 0.0f) {
            int chatX = gWidth - 350;
            int chatY = gHeight - 100;
            DrawTextShadowRaylib(gGame.chemistryChat.text.c_str(), chatX, chatY, 20, GdiToRaylibColor(gGame.chemistryChat.color));
            DrawRectangle(chatX, chatY + 22, (int)(300 * (gGame.chemistryChat.timer / 2.5f)), 2, GdiToRaylibColor(gGame.chemistryChat.color));
        }
    }
    
    if (gGame.phase == Phase::Ready) {
        DrawRectangle(0, 0, gWidth, gHeight, Color{10, 10, 15, 180}); // Darken
        int titleW = MeasureText("SKYLINE DUET 3D", 50);
        DrawTextShadowRaylib("SKYLINE DUET 3D", gWidth / 2 - titleW / 2, gHeight / 2 - 100, 50, WHITE);
        
        int mW = MeasureText("PRESS ENTER FOR MISSION SELECT", 24);
        DrawTextShadowRaylib("PRESS ENTER FOR MISSION SELECT", gWidth / 2 - mW / 2, gHeight / 2, 24, GdiToRaylibColor(RGB(255, 255, 0)));
        
        int cW = MeasureText("PRESS C TO CUSTOMIZE NAYA", 20);
        DrawTextShadowRaylib("PRESS C TO CUSTOMIZE NAYA", gWidth / 2 - cW / 2, gHeight / 2 + 50, 20, Color{150, 150, 150, 255});

        int kW = MeasureText("PRESS K FOR SKILL TREE", 20);
        DrawTextShadowRaylib("PRESS K FOR SKILL TREE", gWidth / 2 - kW / 2, gHeight / 2 + 80, 20, Color{150, 150, 150, 255});

        int gW = MeasureText("PRESS G FOR GTA OPEN DISTRICT", 20);
        DrawTextShadowRaylib("PRESS G FOR GTA OPEN DISTRICT", gWidth / 2 - gW / 2, gHeight / 2 + 110, 20, Color{120, 255, 120, 255});
    }
    if (gGame.phase == Phase::Won) {
        DrawRectangle(0, 0, gWidth, gHeight, Color{10, 10, 15, 180});
        int titleW = MeasureText("ROOFTOP FINISH", 50);
        DrawTextShadowRaylib("ROOFTOP FINISH", gWidth / 2 - titleW / 2, gHeight / 2 - 100, 50, WHITE);
        
        int mW = MeasureText("PRESS ENTER FOR MISSION SELECT", 24);
        DrawTextShadowRaylib("PRESS ENTER FOR MISSION SELECT", gWidth / 2 - mW / 2, gHeight / 2, 24, GdiToRaylibColor(RGB(255, 255, 0)));
    }

    EndDrawing();
}

// ============================================================================
// WINDOW ENTRY POINT
// ============================================================================
int main() {
    // Force software fallback off and enable premium OpenGL context
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(1280, 720, "Skyline Duet 3D");
    SetTargetFPS(60);

    // Load shaders
    gCelShader = LoadShaderFromMemory(celVertexShader, celFragmentShader);
    gBloomShader = LoadShaderFromMemory(nullptr, bloomFragmentShader);
    gScreenTarget = LoadRenderTexture(1280, 720);
    gBuildingTextureTypeLoc = GetShaderLocation(gCelShader, "buildingTextureType"); // Get uniform location

    initAtmosphericParticles();
    initStoryContent();
    gVoice.Init();
    resetGame();

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        if (dt > 0.033f) dt = 0.033f; // Min 30fps clamp for physics stability

        updateGame(dt);
        render();
    }

    // Cleanup resources
    UnloadShader(gCelShader);
    UnloadShader(gBloomShader);
    UnloadRenderTexture(gScreenTarget);
    gVoice.Shutdown();
    CloseWindow();

    return 0;
}

