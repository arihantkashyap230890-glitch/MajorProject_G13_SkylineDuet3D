#pragma once

#include "../core/MathUtil.h"

enum class Phase { Ready, Running, Paused, Won, Customization, LevelSelect, CharacterSelect, SkillTree, CarShop, WeaponShop };
enum ShoesType { SHOES_SNEAKERS, SHOES_LOAFERS, SHOES_BOOTS, SHOES_FORMALS, SHOES_SPORTS };
enum BodyType { BODY_ATHLETIC, BODY_CURVY, BODY_SLIM, BODY_TALL, BODY_COUNT };
enum HairStyle { HAIR_BOB, HAIR_PONYTAIL, HAIR_SHORT, HAIR_LONG, HAIR_SPIKY, HAIR_COUNT };
enum OutfitStyle { OUTFIT_FULLSUIT, OUTFIT_CROPTOP, OUTFIT_SPORTY, OUTFIT_STREET, OUTFIT_COUNT };
enum ColorPreset { COLOR_CRIMSON, COLOR_MINT, COLOR_VIOLET, COLOR_GOLD, COLOR_NEON, COLOR_BLACK, COLOR_COUNT };

struct GameCamera {
    Vec3 position;
    Vec3 target;
    Vec3 forward;
    Vec3 right;
    Vec3 up;
    float focal;
};

struct Building { float x; float z; float width; float depth; float top; COLORREF color; COLORREF trim; int textureType = 0; };
struct Obstacle { float x; float z; float width; float depth; float bottom; float top; COLORREF color; COLORREF trim; bool climbable; std::string kind; };
struct SurfaceHit { bool found; float top; float minX; float maxX; float minZ; float maxZ; bool climbable; };
struct DialogueLine { std::string text; float timer; COLORREF color; };
struct Cloud { Vec3 position; float width; float height; float speed; };
struct Token { Vec3 position; bool collected; };
struct FlyingCar { Vec3 position; Vec3 velocity; float length; COLORREF color; bool active; };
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
struct HackTerminal { Vec3 position; bool used; float rotation; int missionId = -1; };

struct StreetVehicle {
    Vec3 position;
    float heading;
    float speed;
    COLORREF color;
    bool occupied;
    int carType; // 0: sedan, 1: sport, 2: suv
    int speedLevel = 0;
    int nitroLevel = 0;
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
    float breathTimer = 0.0f;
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
    Vec3 weaponTarget = {0.0f, 0.0f, 0.0f};
    int weaponRangeLevel = 0;
    int weaponCooldownLevel = 0;
    int weaponEfficiencyLevel = 0;
    float nitroStamina = 100.0f;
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
    bool inVehicle = false;
    int vehicleIndex = -1;
    int cash = 0;
    float eventTimer;
    float windSpeed = 0.0f;
    float windTarget = 0.0f;
    float windDir = 1.0f;
    float windTimer = 0.0f;
    bool isFPSMode = false;
    bool openWorldMode = false;
    bool gtaMode = false;
    int wantedLevel = 0;

struct CustomizationMenu {
    int selectedIndex = 0;
    float selectorLerp = 0.0f;

};


struct AtmosphericParticle {
    Vector3 position;
    Vector3 velocity;
    Color color;
    float size;
    float life;
};

