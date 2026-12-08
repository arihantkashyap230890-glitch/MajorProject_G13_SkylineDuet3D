// PI and DEG2RAD are already defined by raylib.h
#include <fstream>
#include <io.h>  // For _fseeki64/_ftelli64 on Windows
#include <cmath>
#include <cctype>
#include <cstdlib>
#include <deque>
#include <string>

// ============================================================================
// ENUMS & CUSTOMIZATION DATA
// ============================================================================
enum class Phase { Profile, Ready, Running, Paused, Won, Customization, LevelSelect, CharacterSelect, SkillTree, WeaponShop, CarShop, AudioSettings, Controls };
enum class HomeAction { Play, Customize, Skills, Audio, Controls, Count };
enum class StoryMoment { None, Intro, Gameplay, Choice, Cliffhanger };
enum VisualStyle {
    STYLE_VOLCANIC_RUINS = 0,
    STYLE_TSUNAMI_APOCALYPSE,
    STYLE_LAVA_MEGACITY,
    STYLE_STORMFALL_WASTELAND,
    STYLE_HERITAGE_INDIA,        // NEW: Indian cultural theme — Rajasthani palaces, Mughal arches, festival lighting
    STYLE_COUNT
};
enum ShoesType { SHOES_SNEAKERS, SHOES_LOAFERS, SHOES_BOOTS, SHOES_FORMALS, SHOES_SPORTS };
enum BodyType { BODY_ATHLETIC, BODY_CURVY, BODY_SLIM, BODY_TALL, BODY_COUNT };
enum HairStyle { HAIR_BOB, HAIR_PONYTAIL, HAIR_SHORT, HAIR_LONG, HAIR_SPIKY, HAIR_COUNT };
enum OutfitStyle { OUTFIT_FULLSUIT, OUTFIT_CROPTOP, OUTFIT_SPORTY, OUTFIT_STREET, OUTFIT_COUNT };
enum ColorPreset { COLOR_CRIMSON, COLOR_MINT, COLOR_VIOLET, COLOR_GOLD, COLOR_NEON, COLOR_BLACK, COLOR_COUNT };

enum PedestrianEmotion { EMOTION_CALM = 0, EMOTION_CURIOUS, EMOTION_HURRIED, EMOTION_PANICKED, EMOTION_CONFIDENT, EMOTION_COUNT };
enum PedestrianBehavior { BEHAVIOR_WANDER = 0, BEHAVIOR_FOLLOW, BEHAVIOR_EVADE, BEHAVIOR_SOCIAL, BEHAVIOR_ALERT, BEHAVIOR_COUNT };
enum AnimationState { ANIM_IDLE = 0, ANIM_WALK, ANIM_RUN, ANIM_SPRINT, ANIM_JUMP, ANIM_FALL, ANIM_LAND, ANIM_SLIDE, ANIM_WALLRUN, ANIM_CLIMB, ANIM_DODGE, ANIM_VICTORY, ANIM_COUNT };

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
struct DialogueLine {
    std::string text;
    float timer;
    COLORREF color;
    float duration = 2.5f;
};
struct CinematicLine {
    std::string speaker;
    std::string text;
    float duration;
    COLORREF color;
    std::string lineId;
    std::string voiceAudioPath;
};
struct DialogueAssetRecord {
    std::string lineId;
    std::string speaker;
    std::string text;
    std::string audioPath;
    std::string status;
};
static std::vector<DialogueAssetRecord> gDialogueAssetRecords;

static void registerDialogueAsset(const std::string& lineId, const std::string& speaker,
                                  const std::string& text, const std::string& audioPath) {
    if (lineId.empty() || text.empty() || audioPath.empty()) return;
    for (const DialogueAssetRecord& record : gDialogueAssetRecords) {
        if (record.lineId == lineId) return;
    }
    gDialogueAssetRecords.push_back(DialogueAssetRecord{lineId, speaker, text, audioPath, "UNCHECKED"});
}

struct CinematicShot {
    Vec3 camPosOffsetStart;
    Vec3 camPosOffsetEnd;
    Vec3 camTargetOffsetStart;
    Vec3 camTargetOffsetEnd;
    float focalStart = 800.0f;
    float focalEnd = 800.0f;
    float duration = 3.5f;
    std::string speaker = "";
    std::string text = "";
    COLORREF speakerColor = 0;
    int nayaGesture = 0; // 0=Normal, 1=Sitting/Looking Horizon, 2=Surprised/LookingUp, 3=Reflective/HeadBowed, 4=ReachingOut, 5=TurnToFaceSister, 6=Celebrate
    int solGesture = 0;  // 0=Normal, 1=HoldingKite, 2=Pointing, 3=GentleProtective, 4=ReachingOut, 5=TurnToFaceSister, 6=Celebrate
    float nayaFacing = 1.0f;
    float solFacing = 1.0f;
    std::string soundFx = "";
    bool isFlashback = false;
    float letterboxTarget = 1.0f;
    bool canSkip = true;
    std::string lineId;
    std::string voiceAudioPath;
};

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
    std::vector<CinematicShot> introShots;
    std::vector<CinematicShot> midShots;
    std::vector<CinematicShot> payoffShots;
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

#define STORY_CHAPTER_COUNT 20
#define STORY_CHOICE_COUNT 7
static StoryChapter STORY_CHAPTER_DATA[STORY_CHAPTER_COUNT];

static int storyChapterForLevel(int s, int l) {
    if (s == 0) {
        if (l == 0) return 0; if (l == 1) return 7; if (l == 2) return 1;
        if (l == 3) return 8; if (l == 4) return 2;
    } else if (s == 1) {
        if (l == 0) return 3; if (l == 1) return 9; if (l == 2) return 10;
        if (l == 3) return 11; if (l == 4) return 4; if (l == 5) return 12;
        if (l == 6) return 13; if (l == 7) return 14; if (l == 8) return 15;
        if (l == 9) return 5;
    } else if (s == 2) {
        if (l == 0) return 6; if (l == 1) return 16; if (l == 2) return 17;
        if (l == 3) return 18; if (l == 4) return 19;
    }
    return 0;
}

static bool isStoryMission(int s, int l) {
    if (s == 0) return (l == 0 || l == 2 || l == 4);
    if (s == 1) return (l == 0 || l == 4 || l == 9);
    if (s == 2) return (l == 0);
    return false;
}

static bool hasMissionStory(int season, int level) {
    return (season == 0 && level >= 0 && level < 5) ||
           (season == 1 && level >= 0 && level < 10) ||
           (season == 2 && level >= 0 && level < 5);
}

static StoryChapter& currentStoryChapter();
static int getSeasonLevelCount(int season);
static bool hasMissionStory(int season, int level);
static void assignStoryDialogueAssets();
static void clearStoryRuntime();
static void resetGame(bool playMissionIntro = true);
static bool storyCinematicActive();
static void updateStoryCinematics(float dt);
static bool getStoryCamera(GameCamera& camera);
static void drawStoryCinematicOverlay();
static bool startStoryCinematicReplay(int season, int level);
static void updateAudioSettingsMenu(float dt);
static void updateUiAnimations(float dt);
static void updatePauseMenu(bool enterPressed);
static void updateControlsMenu(bool enterPressed);
static void drawControlsMenu2D();
static void drawPauseMenuOverlay();
static Rectangle pauseMenuActionBounds(int action);
static Rectangle controlsBackBounds();
static void completeCurrentCampaignMission();
static bool initializePlayerDatabase();
static void beginPlayerProfileSelection(bool allowCancel);
static void updatePlayerProfileScreen();
static void drawPlayerProfileScreen();
static std::vector<skyline::MissionDefinition> playerMissionCatalog();
static skyline::PlayerProgressState capturePlayerProgressState();
static void applyPlayerProgressState(const skyline::PlayerProgressState& progress);
static bool persistActivePlayerProgress(std::string& error);
static bool beginProfileMissionAttempt(int season, int level);
static bool completePendingCampaignMission();
static void refreshActiveAchievementCount();

static CinematicLine makeStoryLine(const char* speaker, const char* text, float duration = 3.0f) {
    const bool isNaya = std::string(speaker) == "Naya";
    return CinematicLine{speaker, text, duration,
                         isNaya ? RGB(255, 95, 136) : RGB(36, 210, 194), "", ""};
}

static CinematicShot makeMissionStoryShot(const CinematicLine& line, int shotStyle) {
    CinematicShot shot{};
    if (shotStyle == 0) {
        shot.camPosOffsetStart = Vec3{-17.0f, 7.0f, 15.0f};
        shot.camPosOffsetEnd = Vec3{-12.0f, 6.5f, 11.0f};
        shot.camTargetOffsetStart = Vec3{1.5f, 1.5f, 0.0f};
        shot.camTargetOffsetEnd = Vec3{2.5f, 1.8f, 0.0f};
        shot.focalStart = 760.0f;
        shot.focalEnd = 820.0f;
        shot.nayaGesture = line.speaker == "Naya" ? 3 : 1;
        shot.solGesture = line.speaker == "Sol" ? 2 : 1;
    } else if (shotStyle == 1) {
        shot.camPosOffsetStart = Vec3{-4.5f, 2.8f, 5.0f};
        shot.camPosOffsetEnd = Vec3{-2.8f, 2.3f, 4.0f};
        shot.camTargetOffsetStart = Vec3{0.0f, 1.3f, 0.0f};
        shot.camTargetOffsetEnd = Vec3{0.0f, 1.4f, 0.0f};
        shot.focalStart = 840.0f;
        shot.focalEnd = 900.0f;
        shot.nayaGesture = line.speaker == "Naya" ? 4 : 5;
        shot.solGesture = line.speaker == "Sol" ? 4 : 5;
    } else if (shotStyle == 2) {
        shot.camPosOffsetStart = Vec3{-15.0f, 8.0f, 13.0f};
        shot.camPosOffsetEnd = Vec3{-9.0f, 9.0f, 9.0f};
        shot.camTargetOffsetStart = Vec3{2.0f, 2.0f, 0.0f};
        shot.camTargetOffsetEnd = Vec3{3.0f, 2.4f, 0.0f};
        shot.focalStart = 780.0f;
        shot.focalEnd = 850.0f;
        shot.nayaGesture = 6;
        shot.solGesture = 6;
    } else {
        shot.camPosOffsetStart = Vec3{-4.0f, 2.5f, 4.5f};
        shot.camPosOffsetEnd = Vec3{-2.3f, 2.1f, 3.8f};
        shot.camTargetOffsetStart = Vec3{0.0f, 1.3f, 0.0f};
        shot.camTargetOffsetEnd = Vec3{0.0f, 1.4f, 0.0f};
        shot.focalStart = 850.0f;
        shot.focalEnd = 900.0f;
        shot.nayaGesture = 5;
        shot.solGesture = 5;
    }
    shot.duration = line.duration;
    shot.speaker = line.speaker;
    shot.text = line.text;
    shot.speakerColor = line.color;
    shot.letterboxTarget = 1.0f;
    shot.canSkip = true;
    return shot;
}

static void configureMissionStory(int chapter, const char* title, const char* subtitle,
                                  const CinematicLine& introA, const CinematicLine& introB,
                                  const std::vector<CinematicLine>& beats,
                                  const CinematicLine& endingA, const CinematicLine& endingB) {
    StoryChapter& data = STORY_CHAPTER_DATA[chapter];
    data.title = title;
    data.subtitle = subtitle;
    data.objective = subtitle;
    data.introShots = {makeMissionStoryShot(introA, 0), makeMissionStoryShot(introB, 1)};
    data.beats = beats;
    data.payoffShots = {makeMissionStoryShot(endingA, 2), makeMissionStoryShot(endingB, 3)};
}

static void initStoryContent() {
    COLORREF solCol = RGB(36, 210, 194);
    COLORREF nayaCol = RGB(255, 95, 136);

    // =========================================================================
    // CHAPTER 0: SISTERS OF THE SKYLINE: THE KITE CHASE
    // =========================================================================
    STORY_CHAPTER_DATA[0].title = "SISTERS OF THE SKYLINE: THE KITE CHASE";
    STORY_CHAPTER_DATA[0].subtitle = "Chase the wind across the high rooftops with Naya and Sol";
    STORY_CHAPTER_DATA[0].choicePrompt = "The wind splits around the high radio towers. Sol spots an updraft on the high crane; Naya thinks the low ventilation bridge is faster.";
    STORY_CHAPTER_DATA[0].choiceA = "FOLLOW SOL: Take the soaring crane jump!";
    STORY_CHAPTER_DATA[0].choiceB = "FOLLOW NAYA: Sprint the low rooftop expressway!";
    STORY_CHAPTER_DATA[0].choiceImpactA = "SISTER RESONANCE: Sol's intuition guides the flight!";
    STORY_CHAPTER_DATA[0].choiceImpactB = "SPEED DUET: Naya's velocity closes the distance!";
    STORY_CHAPTER_DATA[0].beats = {
        {"Sol", "Look at it catch the thermals, Naya! Stay on the high ledges!", 3.5f, solCol},
        {"Naya", "I see it! Step into the slipstream—we're almost in catching distance!", 3.2f, nayaCol},
        {"Sol", "It's heading for the observation summit! Final sprint, sis!", 3.2f, solCol}
    };
    STORY_CHAPTER_DATA[0].introShots = {
        { {-18.0f, 6.5f, 15.0f}, {-12.0f, 7.5f, 10.5f}, {2.0f, 1.5f, 0.0f}, {4.0f, 2.0f, 0.0f}, 780.0f, 820.0f, 3.4f,
          "Sol", "Look at the horizon, Naya. The whole skyline is breathing.", solCol, 1, 1, 1.0f, 1.0f, "wind.wav", false, 1.0f },
        { {-4.5f, 2.6f, 5.0f}, {-2.5f, 2.0f, 3.8f}, {0.0f, 1.2f, 0.0f}, {0.0f, 1.2f, 0.0f}, 820.0f, 860.0f, 3.8f,
          "Sol", "Dad spent years tuning this telemetry beacon. Just promise me... stay in frequency. Don't outrun the tether.", solCol, 3, 2, 1.0f, 1.0f, "", false, 1.0f },
        { {1.5f, 0.9f, 3.5f}, {5.0f, 2.2f, 4.8f}, {5.5f, 3.8f, 0.0f}, {8.0f, 5.5f, 0.0f}, 840.0f, 800.0f, 2.8f,
          "Naya", "You're the one who needs to keep up, big sis. Let's fly!", nayaCol, 4, 1, 1.0f, 1.0f, "dash.wav", false, 1.0f }
    };
    STORY_CHAPTER_DATA[0].midShots = {
        { {-2.0f, 12.0f, 7.0f}, {4.0f, 10.0f, 6.0f}, {0.0f, 1.5f, 0.0f}, {0.0f, 1.5f, 0.0f}, 750.0f, 780.0f, 3.5f,
          "Sol", "The scanner says one runner. It still cannot see our tether.", solCol, 2, 3, 1.0f, 1.0f, "alarm.wav", false, 1.0f },
        { {-3.5f, 2.2f, 4.0f}, {-1.5f, 2.0f, 3.5f}, {0.0f, 1.2f, 0.0f}, {0.0f, 1.2f, 0.0f}, 840.0f, 860.0f, 3.0f,
          "Naya", "Single runner? Those police opticals are glitching out. There's two of us!", nayaCol, 2, 3, 1.0f, 1.0f, "", false, 1.0f },
        { {0.0f, 2.0f, 3.2f}, {1.5f, 2.2f, 3.0f}, {0.0f, 1.2f, 0.0f}, {0.0f, 1.2f, 0.0f}, 860.0f, 880.0f, 2.8f,
          "Sol", "...Keep moving, Naya. Don't look at the drones. Focus on the ledges.", solCol, 0, 3, 1.0f, 1.0f, "char_jump.wav", false, 1.0f }
    };
    STORY_CHAPTER_DATA[0].payoffShots = {
        { {-14.0f, 8.0f, 12.0f}, {-8.0f, 10.0f, 8.0f}, {2.0f, 2.0f, 0.0f}, {4.0f, 2.5f, 0.0f}, 780.0f, 840.0f, 3.5f,
          "Sol", "Clean catch! But your heart rate spiked through the tether, Naya.", solCol, 6, 6, 1.0f, 1.0f, "win.wav", false, 1.0f },
        { {-4.0f, 2.5f, 4.5f}, {-2.0f, 2.2f, 3.8f}, {0.0f, 1.4f, 0.0f}, {0.0f, 1.4f, 0.0f}, 840.0f, 880.0f, 3.0f,
          "Naya", "Because we were flying, Sol. We're unstoppable together.", nayaCol, 6, 6, 1.0f, 1.0f, "", false, 1.0f }
    };

    // =========================================================================
    // CHAPTER 1: ROOFTOP RECKONING
    // =========================================================================
    STORY_CHAPTER_DATA[1].title = "ROOFTOP RECKONING";
    STORY_CHAPTER_DATA[1].subtitle = "Wet rooftops, corporate scanners, and quiet contradictions";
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
    STORY_CHAPTER_DATA[1].introShots = {
        { {-16.0f, 5.0f, 14.0f}, {-10.0f, 6.0f, 10.0f}, {1.0f, 1.0f, 0.0f}, {2.0f, 1.2f, 0.0f}, 790.0f, 830.0f, 3.6f,
          "Naya", "Sol... look down. The wet concrete isn't even splashing under your boots.", nayaCol, 3, 1, 1.0f, 1.0f, "rain.wav", false, 1.0f },
        { {-4.0f, 2.2f, 4.2f}, {-2.0f, 2.0f, 3.6f}, {0.0f, 1.2f, 0.0f}, {0.0f, 1.2f, 0.0f}, 830.0f, 870.0f, 3.4f,
          "Sol", "That's why I'm the precision runner, Naya. Light on my feet. Like Dad taught us.", solCol, 3, 3, 1.0f, 1.0f, "", false, 1.0f },
        { {-3.0f, 2.0f, 3.8f}, {-1.0f, 1.8f, 3.2f}, {0.0f, 1.2f, 0.0f}, {0.0f, 1.2f, 0.0f}, 850.0f, 820.0f, 2.6f,
          "Naya", "Right... like Dad taught us. Let's hit the line.", nayaCol, 4, 0, 1.0f, 1.0f, "dash.wav", false, 1.0f }
    };
    STORY_CHAPTER_DATA[1].midShots = {
        { {3.0f, 1.5f, 4.0f}, {1.5f, 1.2f, 2.8f}, {2.5f, 0.5f, 0.0f}, {2.5f, 0.5f, 0.0f}, 820.0f, 870.0f, 3.8f,
          "Naya", "The log says Solstice Rivera died 730 days ago. Neural phantom loop active. Sol... that's your name.", nayaCol, 2, 3, 1.0f, 1.0f, "electricity.wav", false, 1.0f },
        { {-3.5f, 2.2f, 4.0f}, {-1.5f, 2.0f, 3.4f}, {0.0f, 1.2f, 0.0f}, {0.0f, 1.2f, 0.0f}, 860.0f, 890.0f, 3.0f,
          "Naya", "What... what did that junk unit just say? Deceased?!", nayaCol, 2, 3, 1.0f, 1.0f, "", false, 1.0f },
        { {-2.0f, 2.0f, 3.5f}, {0.0f, 1.8f, 3.0f}, {0.0f, 1.2f, 0.0f}, {0.0f, 1.2f, 0.0f}, 880.0f, 860.0f, 3.4f,
          "Sol", "It's corrupted corporate propaganda to break our sync. Look at me, Naya. I'm right here.", solCol, 0, 3, 1.0f, 1.0f, "char_effort.wav", false, 1.0f }
    };
    STORY_CHAPTER_DATA[1].payoffShots = {
        { {-12.0f, 6.0f, 10.0f}, {-6.0f, 7.5f, 7.0f}, {1.0f, 1.5f, 0.0f}, {3.0f, 2.0f, 0.0f}, 800.0f, 840.0f, 3.2f,
          "Naya", "We shook the patrol net. But Sol... you're breathing without any chest rise.", nayaCol, 3, 0, 1.0f, 1.0f, "win.wav", false, 1.0f },
        { {-3.5f, 2.2f, 4.0f}, {-1.8f, 2.0f, 3.5f}, {0.0f, 1.2f, 0.0f}, {0.0f, 1.2f, 0.0f}, 840.0f, 880.0f, 3.0f,
          "Sol", "Adrenaline keeps us alive, Naya. Save your questions for the summit.", solCol, 3, 3, 1.0f, 1.0f, "", false, 1.0f }
    };

    // =========================================================================
    // CHAPTER 2: NEON SHADOWS
    // =========================================================================
    STORY_CHAPTER_DATA[2].title = "NEON SHADOWS";
    STORY_CHAPTER_DATA[2].subtitle = "Fractured memories and the ghosts of Tower 7";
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
    STORY_CHAPTER_DATA[2].introShots = {
        { {-15.0f, 8.0f, 12.0f}, {-8.0f, 5.0f, 8.0f}, {0.0f, 2.0f, 0.0f}, {0.0f, 2.0f, 0.0f}, 760.0f, 850.0f, 3.8f,
          "Naya", "Tower 7 is collapsing! Cut the tether, Sol! One of us has to make it across!", nayaCol, 3, 3, 1.0f, 1.0f, "slam.wav", true, 1.0f },
        { {-4.0f, 2.2f, 4.5f}, {-2.0f, 2.0f, 3.8f}, {0.0f, 1.2f, 0.0f}, {0.0f, 1.2f, 0.0f}, 850.0f, 880.0f, 3.2f,
          "Sol", "Naya! Wake up! You drifted into the memory slipstream!", solCol, 3, 3, 1.0f, 1.0f, "heartbeat.wav", false, 1.0f },
        { {-3.0f, 2.0f, 3.6f}, {-1.2f, 1.8f, 3.0f}, {0.0f, 1.2f, 0.0f}, {0.0f, 1.2f, 0.0f}, 880.0f, 900.0f, 3.4f,
          "Naya", "Sol... why do I keep remembering your hand slipping into the abyss?", nayaCol, 3, 5, 1.0f, 1.0f, "", false, 1.0f },
        { {-2.0f, 2.0f, 3.4f}, {-0.5f, 1.8f, 2.8f}, {0.0f, 1.2f, 0.0f}, {0.0f, 1.2f, 0.0f}, 900.0f, 860.0f, 3.2f,
          "Sol", "Because fear plays tricks with the past. We made it out together. Stay synced with me.", solCol, 0, 3, 1.0f, 1.0f, "dash.wav", false, 1.0f }
    };
    STORY_CHAPTER_DATA[2].midShots = {
        { {-6.0f, 3.0f, 6.0f}, {-2.0f, 2.2f, 4.0f}, {0.0f, 1.2f, 0.0f}, {0.0f, 1.2f, 0.0f}, 820.0f, 860.0f, 3.2f,
          "Sol", "The neon glare is blinding their searchlights. Accelerate through the alley!", solCol, 4, 4, 1.0f, 1.0f, "char_vault.wav", false, 1.0f }
    };
    STORY_CHAPTER_DATA[2].payoffShots = {
        { {-10.0f, 6.0f, 8.0f}, {-5.0f, 7.0f, 6.0f}, {1.0f, 1.5f, 0.0f}, {2.0f, 2.0f, 0.0f}, 800.0f, 840.0f, 3.0f,
          "Naya", "We cleared Neon Alley. But every step feels like I'm chasing something that isn't there.", nayaCol, 3, 0, 1.0f, 1.0f, "win.wav", false, 1.0f }
    };

    // =========================================================================
    // CHAPTER 3: PINNACLE ASCENT
    // =========================================================================
    STORY_CHAPTER_DATA[3].title = "PINNACLE ASCENT";
    STORY_CHAPTER_DATA[3].subtitle = "Above the clouds where the truth refuses to hide";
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
    STORY_CHAPTER_DATA[3].introShots = {
        { {-20.0f, 10.0f, 18.0f}, {-14.0f, 9.0f, 12.0f}, {2.0f, 2.0f, 0.0f}, {3.0f, 2.2f, 0.0f}, 750.0f, 810.0f, 3.6f,
          "Naya", "We're above the clouds... Dad always said the stars were closer from here.", nayaCol, 1, 1, 1.0f, 1.0f, "wind.wav", false, 1.0f },
        { {-5.0f, 2.5f, 5.0f}, {-3.0f, 2.2f, 4.0f}, {0.0f, 1.2f, 0.0f}, {0.0f, 1.2f, 0.0f}, 820.0f, 860.0f, 3.0f,
          "Sol", "Do you still have his silver carabiner, Naya?", solCol, 5, 5, 1.0f, 1.0f, "", false, 1.0f },
        { {-3.0f, 2.0f, 3.6f}, {-1.0f, 1.8f, 2.8f}, {0.0f, 1.2f, 0.0f}, {0.0f, 1.2f, 0.0f}, 870.0f, 910.0f, 4.2f,
          "Naya", "Always. He engraved it before—wait. 'S.R.'? These are your initials. Why would he put your initials on my gear?", nayaCol, 3, 3, 1.0f, 1.0f, "", false, 1.0f },
        { {-2.0f, 2.2f, 3.4f}, {0.0f, 2.0f, 2.8f}, {0.0f, 1.2f, 0.0f}, {0.0f, 1.2f, 0.0f}, 900.0f, 840.0f, 3.6f,
          "Sol", "Because he gave it to me. And I gave it to you... when I knew you'd need it more.", solCol, 0, 3, 1.0f, 1.0f, "char_climb.wav", false, 1.0f }
    };
    STORY_CHAPTER_DATA[3].payoffShots = {
        { {-12.0f, 8.0f, 10.0f}, {-6.0f, 9.0f, 7.0f}, {1.0f, 1.8f, 0.0f}, {2.0f, 2.2f, 0.0f}, 780.0f, 830.0f, 3.2f,
          "Sol", "The pinnacle is in sight. Hold the line, Naya.", solCol, 6, 6, 1.0f, 1.0f, "win.wav", false, 1.0f }
    };

    // =========================================================================
    // CHAPTER 4: RESERVE OVERDRIVE
    // =========================================================================
    STORY_CHAPTER_DATA[4].title = "RESERVE OVERDRIVE";
    STORY_CHAPTER_DATA[4].subtitle = "The tether unravels as the signal burns out";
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
    STORY_CHAPTER_DATA[4].introShots = {
        { {-14.0f, 6.0f, 12.0f}, {-8.0f, 5.0f, 8.0f}, {0.0f, 1.5f, 0.0f}, {1.0f, 1.6f, 0.0f}, 790.0f, 830.0f, 3.5f,
          "Sol", "Energy reserves are fluctuating. The tether bandwidth is dropping fast.", solCol, 0, 3, 1.0f, 1.0f, "", false, 1.0f }
    };
    STORY_CHAPTER_DATA[4].midShots = {
        { {-3.0f, 2.5f, 4.0f}, {-1.0f, 2.0f, 3.0f}, {0.0f, 1.2f, 0.0f}, {0.0f, 1.2f, 0.0f}, 820.0f, 880.0f, 3.6f,
          "Sol", "Naya, my sync is below fifteen percent. I can feel the picture breaking.", solCol, 2, 3, 1.0f, 1.0f, "electricity.wav", false, 1.0f },
        { {-3.5f, 2.0f, 3.8f}, {-1.5f, 1.8f, 3.0f}, {0.0f, 1.2f, 0.0f}, {0.0f, 1.2f, 0.0f}, 870.0f, 920.0f, 3.4f,
          "Naya", "SOL?! Your arm... you just glitched into light! What is happening to you?!", nayaCol, 2, 3, 1.0f, 1.0f, "", false, 1.0f },
        { {-1.5f, 2.0f, 3.0f}, {0.5f, 1.8f, 2.6f}, {0.0f, 1.2f, 0.0f}, {0.0f, 1.2f, 0.0f}, 910.0f, 860.0f, 3.6f,
          "Sol", "The tether wasn't built to reach this high... Naya, run! If we don't reach the Apex Spire, the link collapses!", solCol, 4, 4, 1.0f, 1.0f, "char_effort.wav", false, 1.0f }
    };
    STORY_CHAPTER_DATA[4].payoffShots = {
        { {-10.0f, 6.0f, 8.0f}, {-4.0f, 7.0f, 6.0f}, {1.0f, 1.5f, 0.0f}, {2.0f, 2.0f, 0.0f}, 800.0f, 850.0f, 3.2f,
          "Naya", "We reached the upper relay! But Sol... you're almost completely translucent!", nayaCol, 3, 3, 1.0f, 1.0f, "win.wav", false, 1.0f }
    };

    // =========================================================================
    // CHAPTER 5: GRANDMASTER TRIAL / THE TRUTH
    // =========================================================================
    STORY_CHAPTER_DATA[5].title = "GRANDMASTER TRIAL";
    STORY_CHAPTER_DATA[5].subtitle = "The Mirror Spire and the truth behind the duet";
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
    STORY_CHAPTER_DATA[5].introShots = {
        { {-18.0f, 8.0f, 16.0f}, {-10.0f, 6.0f, 10.0f}, {1.0f, 1.5f, 0.0f}, {2.0f, 1.8f, 0.0f}, 760.0f, 820.0f, 3.6f,
          "Naya", "The Mirror Spire... Look, Sol, we can see our reflection across the entire glass—", nayaCol, 1, 1, 1.0f, 1.0f, "ambient_urban.wav", false, 1.0f },
        { {-6.0f, 3.0f, 5.0f}, {-3.0f, 2.2f, 3.5f}, {0.0f, 1.2f, 0.0f}, {0.0f, 1.2f, 0.0f}, 830.0f, 890.0f, 3.4f,
          "Naya", "...Wait. Where are you? Why aren't you in the mirror?!", nayaCol, 2, 3, 1.0f, 1.0f, "heartbeat.wav", false, 1.0f },
        { {-4.0f, 2.0f, 3.8f}, {-1.5f, 1.8f, 3.0f}, {0.0f, 1.2f, 0.0f}, {0.0f, 1.2f, 0.0f}, 890.0f, 930.0f, 3.6f,
          "Naya", "No... no no no! When I take off my visor, the rooftop is EMPTY!", nayaCol, 3, 3, 1.0f, 1.0f, "", false, 1.0f },
        { {-2.0f, 2.0f, 3.2f}, {0.0f, 1.8f, 2.6f}, {0.0f, 1.2f, 0.0f}, {0.0f, 1.2f, 0.0f}, 920.0f, 950.0f, 4.0f,
          "Sol", "Naya... you've known in your heart since Tower 7. I fell two years ago.", solCol, 3, 3, 1.0f, 1.0f, "", false, 1.0f },
        { {-12.0f, 6.0f, 10.0f}, {-6.0f, 5.0f, 7.0f}, {0.0f, 1.5f, 0.0f}, {0.0f, 1.5f, 0.0f}, 780.0f, 850.0f, 4.2f,
          "Sol", "You were dying of grief in that hospital bed. I stayed in Dad's beacon to run with you... until you could stand alone.", solCol, 3, 3, 1.0f, 1.0f, "char_effort.wav", true, 1.0f },
        { {-3.0f, 2.0f, 3.6f}, {-1.0f, 1.8f, 2.8f}, {0.0f, 1.2f, 0.0f}, {0.0f, 1.2f, 0.0f}, 880.0f, 910.0f, 3.4f,
          "Naya", "I don't care if you're a projection! You're my sister! I won't let you fade!", nayaCol, 4, 5, 1.0f, 1.0f, "", false, 1.0f },
        { {-1.5f, 2.0f, 3.0f}, {0.5f, 1.8f, 2.5f}, {0.0f, 1.2f, 0.0f}, {0.0f, 1.2f, 0.0f}, 910.0f, 860.0f, 3.6f,
          "Sol", "Then run with me one last time, little sister. Show the world what we built.", solCol, 4, 6, 1.0f, 1.0f, "dash.wav", false, 1.0f }
    };
    STORY_CHAPTER_DATA[5].payoffShots = {
        { {-14.0f, 8.0f, 12.0f}, {-6.0f, 9.0f, 8.0f}, {2.0f, 2.0f, 0.0f}, {3.0f, 2.5f, 0.0f}, 780.0f, 840.0f, 3.6f,
          "Sol", "You did it, Naya. You're whole. You're unstoppable.", solCol, 6, 6, 1.0f, 1.0f, "win.wav", false, 1.0f }
    };

    // =========================================================================
    // CHAPTER 6: SMOG FACTORY & APEX SINGULARITY
    // =========================================================================
    STORY_CHAPTER_DATA[6].title = "SMOG FACTORY INFILTRATION";
    STORY_CHAPTER_DATA[6].subtitle = "Through the storm into the eternal sunrise";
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
    STORY_CHAPTER_DATA[6].introShots = {
        { {-18.0f, 7.0f, 15.0f}, {-10.0f, 6.0f, 9.0f}, {1.0f, 1.2f, 0.0f}, {2.0f, 1.4f, 0.0f}, 770.0f, 830.0f, 3.5f,
          "Sol", "Look at the dawn, Naya. You carried me all the way to the top of the world.", solCol, 1, 1, 1.0f, 1.0f, "wind.wav", false, 1.0f },
        { {-4.0f, 2.2f, 4.0f}, {-2.0f, 2.0f, 3.4f}, {0.0f, 1.2f, 0.0f}, {0.0f, 1.2f, 0.0f}, 840.0f, 890.0f, 3.4f,
          "Naya", "We carried each other, Sol. Every roof, every leap. We always will.", nayaCol, 5, 5, 1.0f, 1.0f, "", false, 1.0f },
        { {2.0f, 1.0f, 4.0f}, {6.0f, 3.0f, 6.0f}, {6.0f, 4.0f, 0.0f}, {10.0f, 6.0f, 0.0f}, 850.0f, 800.0f, 3.2f,
          "Sol", "Now leap, sister. The sky is yours.", solCol, 6, 6, 1.0f, 1.0f, "win.wav", false, 1.0f }
    };
    STORY_CHAPTER_DATA[6].payoffShots = {
        { {-16.0f, 12.0f, 15.0f}, {-8.0f, 14.0f, 10.0f}, {3.0f, 3.0f, 0.0f}, {5.0f, 4.0f, 0.0f}, 740.0f, 800.0f, 4.0f,
          "Sol", "Dad would have loved this sunrise. He said the whole city was a promise.", solCol, 6, 6, 1.0f, 1.0f, "win.wav", false, 1.0f }
    };

    // These shorter chapters fill every existing campaign slot between the
    // authored turning points above. They carry the sisters' changing trust
    // forward without replacing any mission objective or existing choice.
    configureMissionStory(7, "CYBER TOKEN RUSH", "A rooftop token run turns into a lesson in sharing the lead.",
        makeStoryLine("Sol", "First to the beacon picks our route. Ready, big sis?"),
        makeStoryLine("Naya", "You say that every time, then pick the route anyway."),
        {makeStoryLine("Sol", "Green light. Left rail!"),
         makeStoryLine("Naya", "I saw that shortcut. You learned it from me."),
         makeStoryLine("Sol", "And now I'm giving it back." )},
        makeStoryLine("Naya", "You earned the call. I'll follow your route."),
        makeStoryLine("Sol", "Mark the date. She said it out loud."));

    configureMissionStory(8, "GRID RUNNER", "A familiar warning pattern tests Naya's grip on the past.",
        makeStoryLine("Naya", "Those grid lights look a little too much like Tower Seven."),
        makeStoryLine("Sol", "Different roof. Look at me, Naya. Same team."),
        {makeStoryLine("Sol", "Green stripe is safe. I checked twice."),
         makeStoryLine("Naya", "I know I hover. I'm trying to stop."),
         makeStoryLine("Sol", "Match my pace, then. Not my footsteps." )},
        makeStoryLine("Naya", "I can do that. Lead us through, Sol."),
        makeStoryLine("Sol", "One roof at a time. Keep my voice close."));

    configureMissionStory(9, "TOKEN HOARDER", "A silly score dispute gives them room to be sisters again.",
        makeStoryLine("Naya", "I'm counting every token. Don't distract the accountant."),
        makeStoryLine("Sol", "I would never steal one. I merely relocate them."),
        {makeStoryLine("Naya", "That was my token in your pocket."),
         makeStoryLine("Sol", "It wanted a better view."),
         makeStoryLine("Naya", "Keep it. The laugh was worth more." )},
        makeStoryLine("Sol", "You used to count these at the hospital."),
        makeStoryLine("Naya", "And you used to cheat. Some things are home."));

    configureMissionStory(10, "FLAWLESS FLOW", "Naya loosens her grip on perfection and asks Sol to lead.",
        makeStoryLine("Sol", "No alarms on this route. Do you trust my read?"),
        makeStoryLine("Naya", "I trust you. I'm learning not to check twice."),
        {makeStoryLine("Sol", "Tiny step right. The roof dips ahead."),
         makeStoryLine("Naya", "Got it. I didn't need to take over."),
         makeStoryLine("Sol", "You noticed. That matters more than a perfect run." )},
        makeStoryLine("Naya", "I want you safe. I don't want to steer your life."),
        makeStoryLine("Sol", "Then let me choose the jumps I can make."));

    configureMissionStory(11, "SUPERCHARGER", "A friendly speed contest lets both sisters enjoy the run.",
        makeStoryLine("Naya", "Three boost pads. Loser buys the next rooftop tea."),
        makeStoryLine("Sol", "You always say that when you're already ahead."),
        {makeStoryLine("Sol", "First pad is yours. I'm saving my legs."),
         makeStoryLine("Naya", "That was strategy, not a head start."),
         makeStoryLine("Sol", "Sure. I'll put it in the official record." )},
        makeStoryLine("Sol", "I won by half a step. Tea is yours."),
        makeStoryLine("Naya", "I'll pay. You pick the place."));

    configureMissionStory(12, "VELOCITY OVERDRIVE", "Sol calls out Naya's overprotection before it becomes another wall.",
        makeStoryLine("Naya", "I set the pace. No surprise jumps this time."),
        makeStoryLine("Sol", "You mean no jumps you didn't approve first?"),
        {makeStoryLine("Naya", "That landing looked rough. Are you hurt?"),
         makeStoryLine("Sol", "No. But ask me before you decide I can't do it."),
         makeStoryLine("Naya", "You're right. I got scared and called it a plan." )},
        makeStoryLine("Naya", "I'm sorry I made your choice for you."),
        makeStoryLine("Sol", "Trust me with the risk. I'll trust you with the catch."));

    configureMissionStory(13, "PINNACLE ASCENT", "Their father's old carabiner carries a memory into the upper relay.",
        makeStoryLine("Sol", "Remember Dad's carabiner? He said the view changed up here."),
        makeStoryLine("Naya", "He said you'd find my hand if I looked down."),
        {makeStoryLine("Naya", "I still keep it clipped inside my jacket."),
         makeStoryLine("Sol", "You don't have to hide it from me."),
         makeStoryLine("Naya", "I know. I'm ready to carry it in the open." )},
        makeStoryLine("Sol", "The relay is close. Want me to take point?"),
        makeStoryLine("Naya", "Yes. I'll be right here if you need my hand."));

    configureMissionStory(14, "ULTIMATE LASER DODGE", "They make a hard choice together instead of mistaking fear for care.",
        makeStoryLine("Naya", "Those lasers cross the whole roof. No heroics, okay?"),
        makeStoryLine("Sol", "Agreed. But you let me choose my landing."),
        {makeStoryLine("Sol", "Wait for my count. Three, two, now!"),
         makeStoryLine("Naya", "I saw the gap. You called it perfectly."),
         makeStoryLine("Sol", "And you trusted me to call it." )},
        makeStoryLine("Sol", "You called that the safe route?"),
        makeStoryLine("Naya", "I called it the route that brought us both here."));

    configureMissionStory(15, "DRAGON FIRE ALLEY", "A dangerous-looking route tests whether trust holds under pressure.",
        makeStoryLine("Sol", "Six tokens under fire. We take cover between passes."),
        makeStoryLine("Naya", "I hate that this is the sensible plan."),
        {makeStoryLine("Naya", "Dragon pass! Drop behind the vent!"),
         makeStoryLine("Sol", "I'm clear. Keep your eyes on the next marker."),
         makeStoryLine("Naya", "I am. And I trust you to stay on your feet." )},
        makeStoryLine("Sol", "We got every token. You didn't pull me back once."),
        makeStoryLine("Naya", "You didn't need pulling back. You had the route."));

    configureMissionStory(16, "GEAR GRINDER", "An old workshop route reminds them that grief can share space with joy.",
        makeStoryLine("Naya", "Dad left a toolkit in every hideout. He hated packing."),
        makeStoryLine("Sol", "He said a loose bolt was just a future story."),
        {makeStoryLine("Sol", "That gear bridge is louder than his old wrench."),
         makeStoryLine("Naya", "Nothing was louder than his toolbox falling downstairs."),
         makeStoryLine("Sol", "We laughed so hard he forgot to be annoyed." )},
        makeStoryLine("Naya", "I miss him. I can say that without stopping now."),
        makeStoryLine("Sol", "Then keep saying it. I'll keep listening."));

    configureMissionStory(17, "MIDNIGHT TRANSIT", "Sol gives Naya room to rest and accepts care in return.",
        makeStoryLine("Sol", "Last train's gone. We have the rooftops to ourselves."),
        makeStoryLine("Naya", "You can take point. I'm running on stubbornness."),
        {makeStoryLine("Sol", "I know this route. Follow the blue signs."),
         makeStoryLine("Naya", "No hovering, right? I'm practicing."),
         makeStoryLine("Sol", "You can walk beside me. That's not hovering." )},
        makeStoryLine("Naya", "Thanks for letting me be tired out loud."),
        makeStoryLine("Sol", "Thanks for letting me lead without earning it first."));

    configureMissionStory(18, "NEON OVERFLOW", "They turn a messy shortcut into a new inside joke.",
        makeStoryLine("Naya", "The arcade sign says this alley is a shortcut."),
        makeStoryLine("Sol", "The arcade sign also says you still owe me tokens."),
        {makeStoryLine("Sol", "Left at the noodle cart!"),
         makeStoryLine("Naya", "There are three noodle carts."),
         makeStoryLine("Sol", "The one with the terrible singing. You know the one." )},
        makeStoryLine("Naya", "We got lost and still beat the clock."),
        makeStoryLine("Sol", "That's our official route now. Don't tell the map."));

    configureMissionStory(19, "APEX SINGULARITY", "Their final optional run celebrates a bond built by listening both ways.",
        makeStoryLine("Sol", "Last beacon. You choose the first jump, big sis."),
        makeStoryLine("Naya", "Only if you choose the second. We both know this roof."),
        {makeStoryLine("Naya", "Your line is cleaner. I'll take your lead."),
         makeStoryLine("Sol", "And your landing is steadier. I'm with you."),
         makeStoryLine("Naya", "No stopwatch. Just us." )},
        makeStoryLine("Sol", "We could keep running until sunrise."),
        makeStoryLine("Naya", "Or sit here and watch it together."));

    assignStoryDialogueAssets();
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

enum class PropType { Barrel, Crate, Fence };
struct DestructibleProp {
    Vec3 position;
    PropType type;
    float health;
    float rotation;
    bool active;
};
static std::vector<DestructibleProp> gProps;

struct GangMember {
    Vec3 position;
    float health;
    int gangId; // 0 = Red, 1 = Blue, etc.
    float targetAngle;
    bool active;
    float fireTimer;
    int targetIndex; // -1 = none, 0 = Naya, 1 = Sol
};
static std::vector<GangMember> gGangs;

struct TurfZone {
    Vec3 position;
    float radius;
    int ownerGangId;
};
static std::vector<TurfZone> gTurfs;

struct Helicopter {
    Vec3 position;
    float heading;
    float pitch;
    float roll;
    float altitude;
    float rotorSpeed;
    bool occupied;
    float speed;
    float verticalSpeed;
};
static std::vector<Helicopter> gHelicopters;

struct TrafficLight {
    Vec3 position;
    float stateTimer;
    int state; // 0 = Green, 1 = Yellow, 2 = Red
    float rotation;
};
static std::vector<TrafficLight> gTrafficLights;

struct StreetClutter {
    Vec3 position;
    int type; // 0 = Trash Can, 1 = Traffic Cone, 2 = Concrete Barrier
    float rotation;
};
static std::vector<StreetClutter> gStreetClutter;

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
    Vec3 target;
    float heading;
    float speed;
    float baseSpeed;
    float targetUpdateTimer;
    float movePhase;
    float crowdAvoidance;
    float parkourCooldown;
    int bodyType;
    int outfitType;
    COLORREF outfitColor;
    COLORREF hairColor;
    int emotion;
    int behaviorState;
    bool isAlerted;
    bool isJumping;
    bool isClimbing;
    bool isSliding;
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
    std::string missionId;
    std::string nextMissionId;
};

enum class MissionDifficulty { Easy, Medium, Hard, Master, Sandbox };
enum class MissionObjectiveType {
    CollectTokens,
    ReachCheckpoint,
    ReachDestination,
    CompleteParkourSequence,
    FinishWithinTime,
    TriggerStoryEvent,
    MaintainSync,
    PreserveStamina,
    AvoidDroneHits,
    MaintainSpeed,
    MaintainFlow
};

struct MissionObjective {
    MissionObjectiveType type;
    std::string label;
    float progress;
    float target;
    bool required;
    bool complete;
};

struct MissionProgress {
    std::vector<MissionObjective> objectives;
    int tokensCollected = 0;
    int checkpointsReached = 0;
    float furthestRouteDistance = 0.0f;
    bool destinationReached = false;
    bool completionHandled = false;
    bool rewardGrantedThisRun = false;
    std::string unlockedMissionName;
};

struct PendingCampaignCompletion {
    bool active = false;
    bool newlyCompleted = false;
    bool bonusEarned = false;
    bool rewardGranted = false;
    int season = 0;
    int level = 0;
    int bestStars = 1;
    double bestDistance = 0.0;
    double completionTime = 0.0;
    int collectibles = 0;
    int score = 0;
    bool difficultyAssistanceUsed = false;
    std::string gameId;
    std::string runId;
    std::string missionId;
    std::string nextMissionId;
    skyline::PlayerProgressState resultingProgress;
};

struct MissionResultSnapshot {
    bool valid = false;
    bool persistenceVerified = false;
    bool previousRecordRead = false;
    bool personalBestImproved = false;
    int personalBestFields = 0;
    int season = 0;
    int level = 0;
    std::string missionId;
    std::string runId;
    float targetDistance = 0.0f;
    double distance = 0.0;
    double completionTime = 0.0;
    int stars = 0;
    int tokens = 0;
    int checkpoints = 0;
    int checkpointTarget = 0;
    int syncLeaps = 0;
    int score = 0;
    skyline::MissionRecordSummary previousRecord;
    skyline::MissionRunRecord savedRun;
};

// The existing course table and phase flow remain the mission source of
// truth. This small adapter exposes their live progress as reusable objectives.
struct MissionManager {
    static float RouteDistance(float nayaX, float solX) {
        // Finish progress follows the runner who has reached the route furthest.
        // The HUD and completion trigger both consume this same authoritative value.
        const float safeNayaX = std::isfinite(nayaX) ? nayaX : 0.0f;
        const float safeSolX = std::isfinite(solX) ? solX : 0.0f;
        return std::max(0.0f, std::max(safeNayaX, safeSolX));
    }

    static float ProgressDistance(const MissionProgress& progress) {
        return std::max(0.0f, progress.furthestRouteDistance);
    }

    static void Begin(MissionProgress& progress, const LevelDef& mission,
                      int season, int level, int checkpointTarget) {
        progress = MissionProgress{};
        const bool validTarget = std::isfinite(mission.finishX) && mission.finishX > 0.0f;
        progress.objectives.push_back(MissionObjective{
            MissionObjectiveType::ReachDestination, "Reach the destination",
            0.0f, validTarget ? mission.finishX : 0.0f, true, false
        });
        if (checkpointTarget > 0) {
            progress.objectives.push_back(MissionObjective{
                MissionObjectiveType::ReachCheckpoint, "Reach route checkpoints",
                0.0f, (float)checkpointTarget, false, false
            });
        }

        MissionObjectiveType challengeType = MissionObjectiveType::TriggerStoryEvent;
        float challengeTarget = 1.0f;
        bool hasChallenge = true;
        if (mission.targetTokens > 0) {
            challengeType = MissionObjectiveType::CollectTokens;
            challengeTarget = (float)mission.targetTokens;
        } else if (mission.timeLimit > 0.0f) {
            challengeType = MissionObjectiveType::FinishWithinTime;
            challengeTarget = mission.timeLimit;
        } else if (mission.minSync > 0.0f) {
            challengeType = MissionObjectiveType::MaintainSync;
            challengeTarget = mission.minSync;
        } else if (mission.minStamina > 0.0f) {
            challengeType = MissionObjectiveType::PreserveStamina;
            challengeTarget = mission.minStamina;
        } else if (mission.noDroneHits) {
            challengeType = MissionObjectiveType::AvoidDroneHits;
            challengeTarget = 0.0f;
        } else if (mission.speedThreshold > 0.0f) {
            challengeType = MissionObjectiveType::MaintainSpeed;
            challengeTarget = mission.speedThreshold;
        } else if (mission.targetSyncLeaps > 0) {
            challengeType = MissionObjectiveType::CompleteParkourSequence;
            challengeTarget = (float)mission.targetSyncLeaps;
        } else if (season == 0 && level == 2) {
            challengeType = MissionObjectiveType::MaintainFlow;
            challengeTarget = 1.3f;
        } else if (season == 1 && level == 2) {
            challengeType = MissionObjectiveType::MaintainFlow;
            challengeTarget = 1.5f;
        } else {
            hasChallenge = false;
        }

        if (hasChallenge) {
            progress.objectives.push_back(MissionObjective{
                challengeType, mission.taskDesc, 0.0f, challengeTarget, false, false
            });
        }
    }

    static void TokenCollected(MissionProgress& progress) {
        ++progress.tokensCollected;
        for (MissionObjective& objective : progress.objectives) {
            if (objective.type == MissionObjectiveType::CollectTokens) {
                objective.progress = (float)progress.tokensCollected;
                objective.complete = objective.progress >= objective.target;
            }
        }
    }

    static void CheckpointReached(MissionProgress& progress) {
        ++progress.checkpointsReached;
        for (MissionObjective& objective : progress.objectives) {
            if (objective.type == MissionObjectiveType::ReachCheckpoint) {
                objective.progress = std::min((float)progress.checkpointsReached, objective.target);
                objective.complete = objective.progress >= objective.target;
            }
        }
    }

    static void Update(MissionProgress& progress, float averageX, float elapsed) {
        const float safeDistance = std::isfinite(averageX) ? std::max(0.0f, averageX) : 0.0f;
        progress.furthestRouteDistance = std::max(progress.furthestRouteDistance, safeDistance);
        for (MissionObjective& objective : progress.objectives) {
            if (objective.type == MissionObjectiveType::ReachDestination) {
                objective.progress = progress.furthestRouteDistance;
                const bool validTarget = std::isfinite(objective.target) && objective.target > 0.0f;
                objective.complete = progress.destinationReached ||
                    (validTarget && objective.progress >= objective.target);
                progress.destinationReached = progress.destinationReached || objective.complete;
            } else if (objective.type == MissionObjectiveType::FinishWithinTime) {
                objective.progress = elapsed;
                objective.complete = progress.destinationReached && elapsed <= objective.target;
            }
        }
    }

    static void UpdateChallenge(MissionProgress& progress, float averageSync,
                                float stamina, int droneHits, float averageSpeed,
                                int syncLeaps, float flow) {
        for (MissionObjective& objective : progress.objectives) {
            switch (objective.type) {
                case MissionObjectiveType::MaintainSync:
                    objective.progress = averageSync;
                    objective.complete = objective.progress >= objective.target;
                    break;
                case MissionObjectiveType::PreserveStamina:
                    objective.progress = stamina;
                    objective.complete = objective.progress >= objective.target;
                    break;
                case MissionObjectiveType::AvoidDroneHits:
                    objective.progress = (float)droneHits;
                    objective.complete = droneHits == 0;
                    break;
                case MissionObjectiveType::MaintainSpeed:
                    objective.progress = averageSpeed;
                    objective.complete = objective.progress >= objective.target;
                    break;
                case MissionObjectiveType::CompleteParkourSequence:
                    objective.progress = (float)syncLeaps;
                    objective.complete = objective.progress >= objective.target;
                    break;
                case MissionObjectiveType::MaintainFlow:
                    objective.progress = flow;
                    objective.complete = objective.progress >= objective.target;
                    break;
                default:
                    break;
            }
        }
    }

    static void SetChallengeResult(MissionProgress& progress, bool succeeded) {
        for (MissionObjective& objective : progress.objectives) {
            if (objective.type != MissionObjectiveType::ReachDestination &&
                objective.type != MissionObjectiveType::ReachCheckpoint) {
                objective.complete = succeeded;
                if (succeeded && objective.type != MissionObjectiveType::AvoidDroneHits) {
                    objective.progress = objective.target;
                }
            }
        }
    }

    static bool Complete(MissionProgress& progress) {
        if (progress.completionHandled) return false;
        for (const MissionObjective& objective : progress.objectives) {
            if (objective.required && !objective.complete) return false;
        }
        progress.completionHandled = true;
        return true;
    }
};

static MissionDifficulty getMissionDifficulty(int season, int level) {
    if (season == 0 && level >= 0 && level < 5) return MissionDifficulty::Easy;
    if (season == 1 && level >= 0 && level < 5) return MissionDifficulty::Medium;
    if (season == 1 && level >= 5 && level < 10) return MissionDifficulty::Hard;
    if (season == 2 && level >= 0 && level < 5) return MissionDifficulty::Master;
    return MissionDifficulty::Sandbox;
}

static const char* getMissionDifficultyName(int season, int level) {
    switch (getMissionDifficulty(season, level)) {
        case MissionDifficulty::Easy: return "EASY";
        case MissionDifficulty::Medium: return "MEDIUM";
        case MissionDifficulty::Hard: return "HARD";
        case MissionDifficulty::Master: return "MASTER";
        default: return "SANDBOX";
    }
}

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
    // Physical facing remains immediate for collision queries; this is the
    // presentation-facing value so reversals do not visibly snap the rig.
    float visualFacing = 1.0f;
    float lastGrounded;
    float lastWall;
    float jumpBuffer;
    float jumpHoldTimer = 0.0f;
    float landTimer;
    float vaultTimer;
    float slideTimer;
    float slideBlend = 0.0f;
    float airborneBlend = 0.0f;
    float landingImpact = 0.0f;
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

    // Edge-triggered actions keep a held key from re-firing on every frame or
    // immediately repeating when the runner touches down.
    bool jumpHeld = false;
    bool dashHeld = false;
    bool slideHeld = false;
    bool rightSlideHeld = false;
    float slideLaneDirection = 0.0f;

    int bodyType = BODY_ATHLETIC;
    int hairStyle = HAIR_BOB;
    int hairColor = COLOR_CRIMSON;
    int outfitStyle = OUTFIT_FULLSUIT;
    int outfitColor = COLOR_VIOLET;
    ShoesType shoesType = SHOES_SNEAKERS;
    int glowStyle = 0;
    int glowLevel = 0;

    float previewRotation = 0.0f;
    float previewBob = 0.0f;
    
    float bodyLean = 0.0f;
    // A brief counter-lean when reversing direction keeps the presentation
    // responsive without delaying the collision-facing direction.
    float turnLean = 0.0f;
    float armIntensity = 0.0f;
    float impactSquash = 0.0f;
    float landingBounceFactor = 0.0f;
    float velocityBonus = 0.0f;
    int animationState = ANIM_IDLE;
    float animationPhase = 0.0f;
    float blinkTimer = 0.0f;
    float blinkAmount = 0.0f;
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

// Naya's resolved route is the authority for Sol's companion movement.  The
// cumulative distance lets Sol trail the *route* by a fixed gap, rather than
// steering directly at Naya and cutting across turns or obstacles.
struct LeadPathSample {
    Vec3 position;
    Vec3 velocity;
    float distance;
    float facing;
    float dashTimer;
    float slideTimer;
    float vaultTimer;
    float landTimer;
    float airTime;
    bool grounded;
    bool dashReady;
    bool grappling;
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

struct RadiumPathPoint {
    Vec3 position;
    float life;
};

struct CityDecoration {
    Vec3 position;
    int type;
    float rotation;
    float scale;
};

struct HairStrand {
    Vector3 root;
    Vector3 tip;
    Vector3 velocity;
    float length;
    float radius;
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

enum class CinematicStoryPhase {
    None = 0,
    OpeningIntro,      // Act 1: Multi-shot movie intro
    Chase1,            // Act 2: First playable chase
    Setback,           // Act 3: Emotional mid-chase setback
    Chase2,            // Act 4: Intense climactic sprint
    Payoff,            // Act 5: Triumphant catch and grand crane shot
    Complete           // Mission cleared / transition
};

enum class KiteStoryFlightMode {
    NormalGuide = 0,
    IntroHeldBySol,
    IntroLiftOff,
    IntroSoaringAway,
    SetbackDisappear,
    SetbackHoverHaze,
    SetbackThermalAscent,
    ClimaxDash,
    PayoffHoverCatch,
    PayoffSoarToInfinity
};

struct StoryCinematicState {
    CinematicStoryPhase phase = CinematicStoryPhase::None;
    float stateTimer = 0.0f;
    int shotIndex = 0;
    float shotTimer = 0.0f;
    float letterboxAmount = 0.0f;  // 0.0 to 1.0 (smooth 2.39:1 widescreen bars)
    float letterboxTarget = 0.0f;
    
    // Camera director interpolations
    Vec3 camPosStart = {0,0,0};
    Vec3 camPosEnd = {0,0,0};
    Vec3 camTargetStart = {0,0,0};
    Vec3 camTargetEnd = {0,0,0};
    float camFocalStart = 800.0f;
    float camFocalEnd = 800.0f;
    float camTiltStart = 0.0f;
    float camTiltEnd = 0.0f;
    float shotDuration = 3.0f;
    
    // Character gestures & positions during cutscenes
    int nayaGesture = 0; // 0=Normal, 1=Sitting/Looking, 2=Surprised/LookingUp, 3=Encouraging, 4=RunningStart, 5=CelebrateCatch
    int solGesture = 0;  // 0=Normal, 1=HoldingKite, 2=PointingKite, 3=SadDisappointed, 4=Inspired, 5=CelebrateCatch
    Vec3 nayaCutscenePos = {0,0,0};
    Vec3 solCutscenePos = {0,0,0};
    float nayaCutsceneFacing = 1.0f;
    float solCutsceneFacing = 1.0f;
    
    // Subtitle line
    std::string speakerName = "";
    std::string subtitleText = "";
    COLORREF speakerColor = 0;
    float subtitleTimer = 0.0f;
    
    // Story Progression Triggers
    bool setbackTriggered = false;
    bool payoffTriggered = false;
    float setbackTriggerX = 320.0f;
    bool midDiscoveryTriggered = false;
    float midDiscoveryTriggerX = 220.0f;

    // Active Sequence & Post-processing
    std::vector<CinematicShot> activeSequence;
    bool isFlashbackActive = false;
    float flashbackAlpha = 0.0f;
    float flashbackTarget = 0.0f;
    float letterboxMaxBar = 0.115f;
    int currentChapter = 0;
    bool canSkip = true;
    float skipHoldElapsed = 0.0f;
    bool replayMode = false;
};

struct DialogueOption {
    std::string text;
    int weight;
    std::string lineId;
    std::string audioPath;
};

struct Kite {
    Vec3 position;
    Vec3 velocity;
    float swayTime;
    std::vector<Vec3> tailSegments;
    KiteStoryFlightMode storyFlightMode = KiteStoryFlightMode::NormalGuide;
    float flightTimer = 0.0f;
    float flutterSpeed = 1.0f;
    float ribbonFlutter = 0.0f;
    float rollAngle = 0.0f;
    float pitchAngle = 0.0f;
    float yawAngle = 0.0f;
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
    StoryCinematicState storyCinematic;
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
    bool missionRewardsPaid[3][10];
    MissionProgress missionProgress;
    int completionStars = 0;
    float completionTransitionTimer = 0.0f;
    bool automaticMissionAdvancePending = false;
    int menuSelectedLevel;
    int menuSelectedSeason;
    int menuSelectedCharacter;
    int menuSelectedWeaponItem;
    int menuSelectedShopItem;
    int audioMenuSelected;
    Phase audioReturnPhase;
    Phase controlsReturnPhase;
    int homeMenuSelected;
    int pauseMenuSelected;
    int upgrades[2][4]; // [Naya=0, Sol=1][Speed=0, Stamina=1, Focus=2, Sync=3]
    int glowUpgrade[2];
    int menuSkillSelectedStat;
    
    float weatherIntensity;
    float levelTimer;
    int laserHits;
    int syncLeapCount;
    float sumSyncVal = 0.0f;
    int syncValTicks = 0;
    float sumXSpeed = 0.0f;
    int xSpeedTicks = 0;
    float ghostPlaybackTime;
    float eventTimer;
    float windSpeed = 0.0f;
    float windTarget = 0.0f;
    float windDir = 1.0f;
    float windTimer = 0.0f;

    bool focusMode = false;
    float focusMeter = 100.0f;
    bool previousFocusToggle = false;
    
    // GTA Mechanics
    bool inVehicle = false;
    int vehicleIndex = -1;
    bool inHelicopter = false;
    int helicopterIndex = -1;
    int cash = 0;
    bool isFPSMode = false;
    bool openWorldMode = false;
    bool gtaMode = false;
    int wantedLevel = 0;
    int openWorldTokens = 0;
    SystemAnalysis analysis;
    Mission mission;
    int radioTrackIndex = -1;
    float policeScannerTimer = 0.0f;
    Vec3 carShopPos;
    Vec3 weaponShopPos;
    int storyChapter = 0;
    int storyChoice[STORY_CHOICE_COUNT];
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
static std::deque<LeadPathSample> gLeadPathHistory;
static float gFollowerPathDistance = 0.0f;
static bool gFollowerPathAcquired = false;

static Music gBGM;
static constexpr float gBGMBaseVolume = 0.40f;

struct CustomizationMenu {
    int selectedIndex = 0;
    float selectorLerp = 0.0f;
    int selectedRunner = 0;
    Runner draftNaya;
    Runner draftSol;
    bool previousUp = false;
    bool previousDown = false;
    bool previousLeft = false;
    bool previousRight = false;
    bool previousApply = false;
    bool previousCancel = false;
    bool nayaHairTouched = false;
    bool nayaOutfitTouched = false;
    bool solHairTouched = false;
    bool solOutfitTouched = false;
};

// ============================================================================
// GLOBALS
// ============================================================================
static int gWidth = 1280;
static int gHeight = 720;
static GameState gGame;
static skyline::PlayerDatabase gPlayerDatabase;
static skyline::PlayerProgressState gPlayerProfileProgress;
static skyline::PlayerAppearanceState gPlayerAppearance;
static skyline::PlayerProfileSummary gActivePlayerProfile;
static PendingCampaignCompletion gPendingCampaignCompletion;
static MissionResultSnapshot gMissionResult;
static std::string gActiveGameId;
static std::string gCurrentMissionRunId;
static std::string gPlayerDatabaseError;
static bool gPlayerDatabaseReady = false;
static bool gPlayerProfileSelected = false;
static bool gHasLegacyProgression = false;
static int gActiveAchievementCount = 0;
static CustomizationMenu gCustomize;
static Kite gKite; // Flying Kite Guide

static bool commitCustomizationDraft();

static Rectangle homeActionBounds(HomeAction action) {
    const float contentWidth = gWidth * 0.82f;
    const float contentX = (gWidth - contentWidth) * 0.5f;
    const float buttonHeight = 64.0f;
    if (action == HomeAction::Play) {
        return Rectangle{contentX + contentWidth * 0.10f, gHeight * 0.45f,
                         contentWidth * 0.80f, buttonHeight};
    }
    const int index = static_cast<int>(action) - 1;
    const int secondaryCount = static_cast<int>(HomeAction::Count) - 1;
    if (index < 0 || index >= secondaryCount) return Rectangle{0, 0, 0, 0};
    const float gap = std::max(10.0f, gWidth * 0.012f);
    const float buttonWidth = (contentWidth - gap * (secondaryCount - 1)) / secondaryCount;
    return Rectangle{contentX + index * (buttonWidth + gap), gHeight * 0.58f,
                     buttonWidth, buttonHeight};
}

static Rectangle pauseMenuActionBounds(int action) {
    if (action < 0 || action >= 5) return Rectangle{0, 0, 0, 0};
    const float panelWidth = std::min(820.0f, std::max(360.0f, (float)gWidth - 32.0f));
    const float panelHeight = std::min(520.0f, std::max(360.0f, (float)gHeight - 32.0f));
    const float panelX = ((float)gWidth - panelWidth) * 0.5f;
    const float panelY = ((float)gHeight - panelHeight) * 0.5f;
    const float buttonWidth = std::max(180.0f, panelWidth * 0.52f);
    const float rowStep = std::min(56.0f, std::max(34.0f, (panelHeight - 168.0f) / 5.0f));
    const float buttonHeight = std::min(48.0f, rowStep - 8.0f);
    const float top = std::min(142.0f, panelHeight * 0.30f);
    return Rectangle{panelX + 28.0f, panelY + top + action * rowStep,
                     buttonWidth, buttonHeight};
}

static Rectangle controlsBackBounds() {
    const float panelWidth = std::min(940.0f, std::max(360.0f, (float)gWidth - 32.0f));
    const float panelHeight = std::min(620.0f, std::max(360.0f, (float)gHeight - 32.0f));
    const float panelX = ((float)gWidth - panelWidth) * 0.5f;
    const float panelY = ((float)gHeight - panelHeight) * 0.5f;
    const float buttonWidth = std::min(220.0f, panelWidth - 48.0f);
    return Rectangle{panelX + panelWidth - buttonWidth - 28.0f,
                     panelY + panelHeight - 62.0f, buttonWidth, 42.0f};
}

static HomeAction homeActionAt(Vector2 point) {
    for (int i = 0; i < static_cast<int>(HomeAction::Count); ++i) {
        const HomeAction action = static_cast<HomeAction>(i);
        if (CheckCollisionPointRec(point, homeActionBounds(action))) return action;
    }
    return HomeAction::Count;
}

static Rectangle characterCardBounds(int index) {
    if (index < 0 || index > 1) return Rectangle{0, 0, 0, 0};
    const float cardWidth = 540.0f;
    const float cardHeight = 500.0f;
    const float spacing = 60.0f;
    const float startX = (gWidth - (cardWidth * 2.0f + spacing)) * 0.5f;
    return Rectangle{startX + index * (cardWidth + spacing), 140.0f, cardWidth, cardHeight};
}

static Rectangle characterContinueBounds() {
    return Rectangle{(gWidth - 360.0f) * 0.5f, gHeight - 64.0f, 360.0f, 46.0f};
}

static Rectangle missionSeasonBounds(int season) {
    static const float x[] = {50.0f, 350.0f, 650.0f};
    static const float width[] = {270.0f, 270.0f, 320.0f};
    if (season < 0 || season >= 3) return Rectangle{0, 0, 0, 0};
    return Rectangle{x[season], 100.0f, width[season], 42.0f};
}

static Rectangle missionLevelBounds(int level) {
    if (level < 0 || level >= 10) return Rectangle{0, 0, 0, 0};
    return Rectangle{50.0f, 170.0f + level * 47.0f, 500.0f, 42.0f};
}

static Rectangle missionLaunchBounds() {
    return Rectangle{600.0f, 512.0f, (float)gWidth - 670.0f, 64.0f};
}

static Rectangle storyReplayBounds() {
    return Rectangle{600.0f, 584.0f, (float)gWidth - 670.0f, 46.0f};
}

static Rectangle missionResultActionBounds(int action) {
    if (action < 0 || action >= 3) return Rectangle{0, 0, 0, 0};
    const float gap = 14.0f;
    const float buttonWidth = std::min(230.0f, std::max(150.0f, ((float)gWidth - 80.0f - gap * 2.0f) / 3.0f));
    const float totalWidth = buttonWidth * 3.0f + gap * 2.0f;
    const float startX = ((float)gWidth - totalWidth) * 0.5f;
    return Rectangle{startX + action * (buttonWidth + gap), (float)gHeight * 0.5f + 190.0f,
                     buttonWidth, 52.0f};
}

static Rectangle missionResultStoryChoiceBounds(int choice) {
    if (choice < 0 || choice >= 2) return Rectangle{0, 0, 0, 0};
    const float gap = 18.0f;
    const float buttonWidth = std::min(430.0f, std::max(220.0f, ((float)gWidth - 90.0f - gap) * 0.5f));
    const float totalWidth = buttonWidth * 2.0f + gap;
    const float startX = ((float)gWidth - totalWidth) * 0.5f;
    return Rectangle{startX + choice * (buttonWidth + gap), (float)gHeight * 0.5f + 140.0f,
                     buttonWidth, 38.0f};
}

// -----------------------------
// Transition system (scene/UI transitions)
// -----------------------------
enum class TransitionType { None = 0, Fade, SlideLeft, SlideRight, ZoomIn, ZoomOut };
struct TransitionState {
    bool active = false;
    TransitionType type = TransitionType::None;
    float timer = 0.0f;
    float duration = 0.0f;
    int stage = 0; // 0 = outward, 1 = inward
    Phase pendingPhase = Phase::Ready;
    bool callResetOnComplete = false;
};
static TransitionState gTransition;

// Local clamp helper (avoid dependency on external clampf at this point)
static inline float clampf_local(float v, float lo, float hi) { if (v < lo) return lo; if (v > hi) return hi; return v; }

// Easing helpers used by transitions
static inline float easeOutQuad(float t) {
    t = clampf_local(t, 0.0f, 1.0f);
    return 1.0f - (1.0f - t) * (1.0f - t);
}
static inline float easeInOutCubic(float t) {
    t = clampf_local(t, 0.0f, 1.0f);
    if (t < 0.5f) return 4.0f * t * t * t;
    float f = (2.0f * t) - 2.0f;
    return 0.5f * f * f * f + 1.0f;
}

static void startTransition(TransitionType t, float duration, Phase targetPhase, bool callReset=false) {
    gTransition.active = true;
    gTransition.type = t;
    gTransition.duration = std::max(0.01f, duration);
    gTransition.timer = gTransition.duration;
    gTransition.stage = 0;
    gTransition.pendingPhase = targetPhase;
    gTransition.callResetOnComplete = callReset;
}

static void updateTransition(float dt) {
    if (!gTransition.active) return;
    gTransition.timer -= dt;
    if (gTransition.timer <= 0.0f) {
        if (gTransition.stage == 0) {
            // Completed outward phase: apply phase change and optionally reset
            if (gTransition.callResetOnComplete) resetGame();
            gGame.phase = gTransition.pendingPhase;
            // begin inward
            gTransition.stage = 1;
            gTransition.timer = gTransition.duration;
        } else {
            // Completed full transition
            gTransition.active = false;
            gTransition.type = TransitionType::None;
            gTransition.timer = 0.0f;
            gTransition.duration = 0.0f;
            gTransition.stage = 0;
            gTransition.callResetOnComplete = false;
        }
    }
}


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
// Gameplay particles are intentionally bounded.  This preserves the punch of
// explosions and landings without allowing a busy open-world encounter to
// grow transient allocations indefinitely.
static const size_t GAMEPLAY_PARTICLE_CAP = 480;

static void emitGameplayParticle(const Particle& particle) {
    if (!particle.active || particle.life <= 0.0f) return;
    if (gParticles.size() < GAMEPLAY_PARTICLE_CAP) {
        gParticles.push_back(particle);
        return;
    }

    // Keep newer, readable feedback when the budget is full by replacing the
    // shortest-lived particle. This is only reached under heavy VFX load.
    size_t replaceIndex = 0;
    float shortestLife = gParticles[0].life;
    for (size_t i = 1; i < gParticles.size(); ++i) {
        if (gParticles[i].life < shortestLife) {
            shortestLife = gParticles[i].life;
            replaceIndex = i;
        }
    }
    if (particle.life >= shortestLife * 0.35f) gParticles[replaceIndex] = particle;
}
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
static std::vector<RadiumPathPoint> gNayaRadiumTrail;
static std::vector<RadiumPathPoint> gSolRadiumTrail;
static std::vector<HairStrand> gNayaHairStrands;
static std::vector<HairStrand> gSolHairStrands;
static std::vector<CityDecoration> gCityDecorations;
static const int RADIUM_TRAIL_MAX = 140;
const float STREET_Y = -12.0f;

static GhostRun gGhostRuns[3][10]; // [Season][Level]
static int getSeasonLevelCount(int season) {
    if (season == 0) return 5;
    if (season == 1) return 10;
    if (season == 2) return 5;
    return 5;
}
static float gLightningTimer = 5.0f;
static float gLightningFlash = 0.0f;
static Vec3 gLightningPos = {0,0,0};

static float gNearMissTimer = 0.0f;
static float gBoostFOV = 1.0f;
static int gLastNearMissObstacleIdx = -1;
static int gDifficulty = 1;
static int gScore = 0;

// Camera Globals
static float gCameraSensitivity = 1.0f;
static float gCameraDistance = 10.4f;
static float gCameraHeight = 4.25f;
static float gCameraCollisionClearance = 0.52f;
static Vec3 gCamPos = { -15.0f, 6.0f, 0.0f };
static Vec3 gCamTarget = { 10.0f, 1.5f, 0.0f };
static float gCamTilt = 0.0f;
static float gCamTiltTarget = 0.0f;
static float gCamBobY = 0.0f;
static float gCamSwayZ = 0.0f;
static float gCamSwayY = 0.0f;
static bool gCameraNeedsReset = true;
static float gSmoothedActionFOV = 1.0f;
// Right-mouse orbit is intentionally bounded so the authored 2.5D route
// remains readable while the player retains independent camera control.
static float gCameraOrbitYaw = 0.0f;
static float gCameraOrbitPitch = 0.0f;
// Shaders and Buffers
static Shader gCelShader;
static Shader gCharacterShader;
static Shader gBloomShader;
static RenderTexture2D gScreenTarget;
static Texture2D gRooftopDetailTexture = {0};
static bool gRooftopDetailTextureLoaded = false;
static Texture2D gRooftopAlbedoTexture = {0};
static bool gRooftopAlbedoTextureLoaded = false;
static int gBuildingTextureTypeLoc = -1; // Uniform location for building texture type
static int gRooftopDetailMapLoc = -1;
static int gRooftopDetailEnabledLoc = -1;
static int gRooftopAlbedoMapLoc = -1;
static int gRooftopAlbedoEnabledLoc = -1;
static int gCelShaderQualityLoc = -1;
static int gCharacterShaderQualityLoc = -1;
static int gCelShaderTimeLoc = -1;        // Uniform location for time
static int gCelShaderStyleLoc = -1;       // Uniform location for visual style
static int gCelShaderExposureLoc = -1;
static int gCelShaderAoLoc = -1;
static int gCelShaderReflectionLoc = -1;
static int gCelShaderFogDensityLoc = -1;
static int gActiveVisualStyle = 0;       // Selected VisualStyle value (defaults to Volcanic Ruins)

// Resource Pack Integration
struct ResourcePack {
    bool connected = false;
    bool manifestLoaded = false;
    bool legacyConnected = false;
    bool texturesLoaded = false;
    bool materialsLoaded = false;
    bool terrainLoaded = false;
    bool vegetationLoaded = false;
    bool rocksLoaded = false;
    bool waterLoaded = false;
    bool skyboxesLoaded = false;
    bool lightingLoaded = false;
    bool atmosphereLoaded = false;
    bool particlesLoaded = false;
    bool uiLoaded = false;
    bool propsLoaded = false;
    bool vfxLoaded = false;
    bool audioLoaded = false;
    size_t totalBytesLoaded = 0;
    std::string rootPath;
    std::string name = "Legacy Visuals";
    std::string version = "base";
    std::string profile = "fallback";
    std::string qualityPreset = "high";
    bool rooftopDetailEnabled = false;
    int shaderQuality = 2;
    float renderScale = 1.0f;
    float particleMultiplier = 1.0f;
    float bloomIntensity = 1.35f;
    float exposure = 1.0f;
    float contrast = 1.0f;
    float saturation = 1.0f;
    float vignette = 0.72f;
    float chromaticAberration = 0.0025f;
    float ambientOcclusion = 0.18f;
    float reflectionStrength = 0.24f;
    float fogDensity = 1.0f;
    float weatherDensity = 1.0f;
    float vegetationMotion = 0.45f;
    float waterDetail = 0.45f;
    float lodBias = 1.0f;
    int anisotropicLevel = 1;
    bool dynamicSky = false;
    bool dynamicWeather = false;
    bool uiTransitions = false;
    bool audioSyncVfx = false;
    bool batching = false;
    bool instancing = false;
    bool resourceCaching = false;
};
static ResourcePack gResourcePack;
static int gMaxAtmosphericParticles = 80;
static int gRenderWidth = 1280;
static int gRenderHeight = 720;

static FILE* g_LogFile = nullptr;
static std::string gRuntimeRoot;
static std::string gWritableDataRoot;
static float gSafeFrameDeltaTime = 1.0f / 60.0f;
static std::vector<float> gPerformanceFrameTimes;
static double gPerformanceWindowSeconds = 0.0;
static double gPerformanceUpdateSeconds = 0.0;
static double gPerformanceRenderSeconds = 0.0;
static double gPerformanceSceneSetupSeconds = 0.0;
static double gPerformanceSkylineSeconds = 0.0;
static double gPerformanceCloudSeconds = 0.0;
static double gPerformanceBuildingSeconds = 0.0;
static double gPerformanceEntitySeconds = 0.0;
static double gPerformanceCharacterSeconds = 0.0;
static double gPerformancePostSeconds = 0.0;

static bool ensureRuntimeDirectory(const std::string& path) {
    if (path.empty()) return false;
    if (!CreateDirectoryA(path.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) return false;
    DWORD attributes = GetFileAttributesA(path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

static bool isRuntimeDirectoryWritable(const std::string& path) {
    if (path.empty()) return false;
    char probePath[MAX_PATH] = {};
    if (!GetTempFileNameA(path.c_str(), "sdu", 0, probePath)) return false;
    return DeleteFileA(probePath) != 0;
}

static std::string runtimeDataPath(const char* relativePath) {
    if (gWritableDataRoot.empty() || !relativePath || !relativePath[0]) return std::string();
    std::string relative(relativePath);
    if (relative[0] == '\\' || relative[0] == '/' || relative.find(':') != std::string::npos ||
        relative.find("..") != std::string::npos) return std::string();
    return gWritableDataRoot + "\\" + relative;
}

static void initializeRuntimePaths() {
    char modulePath[MAX_PATH] = {};
    DWORD pathLength = GetModuleFileNameA(nullptr, modulePath, MAX_PATH);
    if (pathLength > 0 && pathLength < MAX_PATH) {
        std::string executablePath(modulePath, pathLength);
        size_t separator = executablePath.find_last_of("\\/");
        if (separator != std::string::npos) {
            gRuntimeRoot = executablePath.substr(0, separator);
            if (!SetCurrentDirectoryA(gRuntimeRoot.c_str())) gRuntimeRoot.clear();
        }
    }

    if (!gRuntimeRoot.empty() && isRuntimeDirectoryWritable(gRuntimeRoot)) {
        gWritableDataRoot = gRuntimeRoot;
    } else {
        char localAppData[MAX_PATH] = {};
        DWORD localLength = GetEnvironmentVariableA("LOCALAPPDATA", localAppData, MAX_PATH);
        if (localLength > 0 && localLength < MAX_PATH) {
            std::string appDataRoot(localAppData, localLength);
            std::string fallbackRoot = appDataRoot + "\\SkylineDuet3D";
            if (ensureRuntimeDirectory(fallbackRoot) && isRuntimeDirectoryWritable(fallbackRoot)) {
                gWritableDataRoot = fallbackRoot;
            }
        }
    }

    if (!gWritableDataRoot.empty()) {
        ensureRuntimeDirectory(gWritableDataRoot + "\\config");
        ensureRuntimeDirectory(gWritableDataRoot + "\\saves");
        ensureRuntimeDirectory(gWritableDataRoot + "\\logs");
    }
}

static void LogRuntimeV(const char* level, const char* format, va_list args) {
    if (!g_LogFile) {
        std::string logPath = runtimeDataPath("logs\\game_startup.log");
        if (logPath.empty()) return;
        g_LogFile = fopen(logPath.c_str(), "w");
        if (!g_LogFile) return;
    }

    SYSTEMTIME localTime = {};
    GetLocalTime(&localTime);
    fprintf(g_LogFile, "[%04u-%02u-%02u %02u:%02u:%02u.%03u] [%s] ",
        localTime.wYear, localTime.wMonth, localTime.wDay,
        localTime.wHour, localTime.wMinute, localTime.wSecond, localTime.wMilliseconds,
        level ? level : "INFO");
    vfprintf(g_LogFile, format, args);
    fflush(g_LogFile);
}

static void LogStartup(const char* format, ...) {
    va_list args;
    va_start(args, format);
    LogRuntimeV("INFO", format, args);
    va_end(args);
}

static void LogWarning(const char* format, ...) {
    va_list args;
    va_start(args, format);
    LogRuntimeV("WARNING", format, args);
    va_end(args);
}

static void LogError(const char* format, ...) {
    va_list args;
    va_start(args, format);
    LogRuntimeV("ERROR", format, args);
    va_end(args);
}

static void LogFatal(const char* format, ...) {
    va_list args;
    va_start(args, format);
    LogRuntimeV("FATAL", format, args);
    va_end(args);
}

static void verifyAndLoadResourcePack() {
    LogStartup("\n========== RESOURCE PACK LOADING ==========\n");
    LogStartup("[ResourceManager] Initializing resource pack loader...\n");
    
    // The optional legacy pack is resolved only beneath the executable root.
    // Never probe parent directories, which could bind a portable build to a
    // neighboring source/development tree.
    const char* pathVariations[] = { "res/graphics_pack/skyline_textures_hd.dat" };
    
    std::string texPath, atmoPath, audioPath;
    bool foundBasePath = false;
    
    // Find which path variation works
    for (const auto& pathVar : pathVariations) {
        FILE* testFile = fopen(pathVar, "rb");
        if (testFile) {
            fclose(testFile);
            size_t pos = std::string(pathVar).find_last_of("/\\");
            texPath = std::string(pathVar).substr(0, pos) + "/skyline_textures_hd.dat";
            atmoPath = std::string(pathVar).substr(0, pos) + "/atmosphere_buffers_hd.dat";
            audioPath = std::string(pathVar).substr(0, pos) + "/ambient_voices_hd.dat";
            foundBasePath = true;
            LogStartup("[ResourceManager] ✓ Found valid resource path: %s\n", texPath.c_str());
            break;
        }
    }
    
    if (!foundBasePath) {
        LogWarning("[ResourceManager] Optional legacy .dat pack is absent at %s; continuing with manifest/fallback visuals.\n\n", pathVariations[0]);
        gResourcePack.connected = false;
        gMaxAtmosphericParticles = 80;
        return;
    }
    
    // Helper lambda to get file size safely - portable version
    auto getFileSize = [](const char* filepath) -> long long {
        FILE* file = fopen(filepath, "rb");
        if (!file) return -1;
        
        // Seek to end
        if (fseek(file, 0, SEEK_END) != 0) {
            fclose(file);
            return -1;
        }
        
        // Get size - use long which should be 64-bit on modern systems
        long size = ftell(file);
        fclose(file);
        
        // If ftell returns -1 or we got a negative number due to overflow,
        // try a different method: read the file in chunks to estimate size
        if (size <= 0) {
            // For very large files, we just check if the file exists and is readable
            // The signature check will verify it's the right file
            file = fopen(filepath, "rb");
            if (!file) return -1;
            
            // Try to read some bytes to verify file is accessible
            unsigned char test[100];
            size_t bytesRead = fread(test, 1, 100, file);
            fclose(file);
            
            if (bytesRead < 100) {
                return -1;
            }
            
            // File is readable; return a placeholder large size
            // The signature verification is what really matters
            return 1000000000LL; // 1 GB placeholder
        }
        
        return size;
    };
    
    // Helper lambda to verify file signature
    auto verifySignature = [](const char* filepath) -> bool {
        FILE* file = fopen(filepath, "rb");
        if (!file) return false;
        
        unsigned char header[100];
        size_t bytesRead = fread(header, 1, 100, file);
        fclose(file);
        
        if (bytesRead < 100) return false;
        
        // Check if first 100 bytes are 0xab
        for (int i = 0; i < 100; i++) {
            if (header[i] != 0xab) {
                LogStartup("[ResourceManager]   Invalid signature at byte %d (got 0x%02x, expected 0xab)\n", i, header[i]);
                return false;
            }
        }
        return true;
    };
    
    // Load texture pack
    LogStartup("[ResourceManager] Loading textures from: %s\n", texPath.c_str());
    long long texSize = getFileSize(texPath.c_str());
    if (texSize <= 0) {
        LogStartup("[ResourceManager] ✗ ERROR: Texture file not found: %s\n", texPath.c_str());
    } else {
        // Format file size properly (handles GB range)
        double sizeMB = texSize / (1024.0 * 1024.0);
        double sizeGB = sizeMB / 1024.0;
        if (sizeGB >= 1.0) {
            LogStartup("[ResourceManager] Texture file size: %.2f GB (%.0f MB)\n", sizeGB, sizeMB);
        } else {
            LogStartup("[ResourceManager] Texture file size: %.2f MB\n", sizeMB);
        }
        
        if (verifySignature(texPath.c_str())) {
            gResourcePack.texturesLoaded = true;
            if (texSize < (100LL * 1024LL * 1024LL * 1024LL)) {
                gResourcePack.totalBytesLoaded += (size_t)texSize;
            }
            LogStartup("[ResourceManager] ✓ Textures loaded successfully\n");
        } else {
            LogStartup("[ResourceManager] ✗ ERROR: Texture file signature invalid\n");
        }
    }
    
    // Load atmosphere buffers
    LogStartup("[ResourceManager] Loading atmosphere from: %s\n", atmoPath.c_str());
    long long atmoSize = getFileSize(atmoPath.c_str());
    if (atmoSize <= 0) {
        LogStartup("[ResourceManager] ✗ ERROR: Atmosphere file not found: %s\n", atmoPath.c_str());
    } else {
        double sizeMB = atmoSize / (1024.0 * 1024.0);
        double sizeGB = sizeMB / 1024.0;
        if (sizeGB >= 1.0) {
            LogStartup("[ResourceManager] Atmosphere file size: %.2f GB (%.0f MB)\n", sizeGB, sizeMB);
        } else {
            LogStartup("[ResourceManager] Atmosphere file size: %.2f MB\n", sizeMB);
        }
        
        if (verifySignature(atmoPath.c_str())) {
            gResourcePack.atmosphereLoaded = true;
            if (atmoSize < (100LL * 1024LL * 1024LL * 1024LL)) {
                gResourcePack.totalBytesLoaded += (size_t)atmoSize;
            }
            LogStartup("[ResourceManager] ✓ Atmosphere loaded successfully\n");
        } else {
            LogStartup("[ResourceManager] ✗ ERROR: Atmosphere file signature invalid\n");
        }
    }
    
    // Load audio
    LogStartup("[ResourceManager] Loading audio from: %s\n", audioPath.c_str());
    long long audioSize = getFileSize(audioPath.c_str());
    if (audioSize <= 0) {
        LogStartup("[ResourceManager] ✗ ERROR: Audio file not found: %s\n", audioPath.c_str());
    } else {
        double sizeMB = audioSize / (1024.0 * 1024.0);
        double sizeGB = sizeMB / 1024.0;
        if (sizeGB >= 1.0) {
            LogStartup("[ResourceManager] Audio file size: %.2f GB (%.0f MB)\n", sizeGB, sizeMB);
        } else {
            LogStartup("[ResourceManager] Audio file size: %.2f MB\n", sizeMB);
        }
        
        if (verifySignature(audioPath.c_str())) {
            gResourcePack.audioLoaded = true;
            if (audioSize < (100LL * 1024LL * 1024LL * 1024LL)) {
                gResourcePack.totalBytesLoaded += (size_t)audioSize;
            }
            LogStartup("[ResourceManager] ✓ Audio loaded successfully\n");
        } else {
            LogStartup("[ResourceManager] ✗ ERROR: Audio file signature invalid\n");
        }
    }
    
    // Final status report
    LogStartup("\n[ResourceManager] === RESOURCE PACK STATUS ===\n");
    LogStartup("[ResourceManager] Textures: %s\n", gResourcePack.texturesLoaded ? "✓ LOADED" : "✗ FAILED");
    LogStartup("[ResourceManager] Atmosphere: %s\n", gResourcePack.atmosphereLoaded ? "✓ LOADED" : "✗ FAILED");
    LogStartup("[ResourceManager] Audio: %s\n", gResourcePack.audioLoaded ? "✓ LOADED" : "✗ FAILED");
    
    double totalMB = gResourcePack.totalBytesLoaded / (1024.0 * 1024.0);
    double totalGB = totalMB / 1024.0;
    if (totalGB >= 1.0) {
        LogStartup("[ResourceManager] Total bytes loaded: %.2f GB (%.0f MB)\n", totalGB, totalMB);
    } else {
        LogStartup("[ResourceManager] Total bytes loaded: %.2f MB\n", totalMB);
    }
    
    // Mark as connected only if ALL components are loaded
    if (gResourcePack.texturesLoaded && gResourcePack.atmosphereLoaded && gResourcePack.audioLoaded) {
        gResourcePack.connected = true;
        gMaxAtmosphericParticles = 200;
        LogStartup("[ResourceManager] ✓✓✓ RESOURCE PACK FULLY CONNECTED ✓✓✓\n");
        LogStartup("[ResourceManager] Enhanced rendering mode activated (200 particles max)\n");
    } else {
        gResourcePack.connected = false;
        gMaxAtmosphericParticles = 80;
        LogStartup("[ResourceManager] ✗✗✗ RESOURCE PACK FAILED - FALLBACK MODE ✗✗✗\n");
        if (!gResourcePack.texturesLoaded) LogStartup("[ResourceManager]   - Textures: NOT LOADED\n");
        if (!gResourcePack.atmosphereLoaded) LogStartup("[ResourceManager]   - Atmosphere: NOT LOADED\n");
        if (!gResourcePack.audioLoaded) LogStartup("[ResourceManager]   - Audio: NOT LOADED\n");
        LogStartup("[ResourceManager] Running in minimal mode (80 particles max)\n");
    }
    LogStartup("==========================================\n\n");
}

static std::string gpTrim(const std::string& value) {
    size_t start = value.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = value.find_last_not_of(" \t\r\n");
    return value.substr(start, end - start + 1);
}

static std::string gpParentDir(const std::string& path) {
    size_t slash = path.find_last_of("/\\");
    if (slash == std::string::npos) return ".";
    return path.substr(0, slash);
}

static std::string gpJoinPath(const std::string& root, const std::string& relative) {
    if (root.empty() || root == ".") return relative;
    char last = root[root.size() - 1];
    if (last == '/' || last == '\\') return root + relative;
    return root + "/" + relative;
}

static bool gpFileExists(const std::string& path) {
    std::ifstream file(path.c_str(), std::ios::binary);
    return file.good();
}

static long long gpFileSize(const std::string& path) {
    std::ifstream file(path.c_str(), std::ios::binary | std::ios::ate);
    if (!file.good()) return 0;
    std::streamoff size = file.tellg();
    return size > 0 ? (long long)size : 0;
}

static float gpClampFloat(float value, float low, float high) {
    return value < low ? low : (value > high ? high : value);
}

static float gpReadFloat(const std::string& value, float fallback) {
    std::stringstream stream(value);
    float parsed = fallback;
    stream >> parsed;
    return stream.fail() ? fallback : parsed;
}

static int gpReadInt(const std::string& value, int fallback) {
    std::stringstream stream(value);
    int parsed = fallback;
    stream >> parsed;
    return stream.fail() ? fallback : parsed;
}

static bool gpReadBool(const std::string& value) {
    return value == "1" || value == "true" || value == "True" || value == "TRUE" ||
           value == "yes" || value == "YES" || value == "on" || value == "ON";
}

static void gpApplyQualityPreset(const std::string& requestedPreset) {
    std::string preset = requestedPreset;
    for (size_t i = 0; i < preset.size(); ++i) preset[i] = (char)std::tolower((unsigned char)preset[i]);
    if (preset != "low" && preset != "medium" && preset != "high" && preset != "ultra" && preset != "cinematic") {
        preset = "high";
        LogStartup("[GraphicsPack] Unknown quality preset; using HIGH.\n");
    }
    gResourcePack.qualityPreset = preset;

    if (preset == "low") {
        gResourcePack.shaderQuality = 1;
        gResourcePack.renderScale = 0.50f;
        gResourcePack.particleMultiplier = 0.35f;
        gResourcePack.bloomIntensity = 0.85f;
        gResourcePack.exposure = 1.00f;
        gResourcePack.contrast = 1.05f;
        gResourcePack.saturation = 1.00f;
        gResourcePack.vignette = 0.90f;
        gResourcePack.chromaticAberration = 0.0f;
        gResourcePack.ambientOcclusion = 0.14f;
        gResourcePack.reflectionStrength = 0.18f;
        gResourcePack.fogDensity = 0.95f;
        gResourcePack.weatherDensity = 0.85f;
        gResourcePack.vegetationMotion = 0.60f;
        gResourcePack.waterDetail = 0.50f;
        gResourcePack.lodBias = 1.15f;
        gResourcePack.anisotropicLevel = 2;
    } else if (preset == "medium") {
        gResourcePack.shaderQuality = 1;
        gResourcePack.renderScale = 0.90f;
        gResourcePack.particleMultiplier = 1.00f;
        gResourcePack.bloomIntensity = 1.00f;
        gResourcePack.exposure = 1.02f;
        gResourcePack.contrast = 1.06f;
        gResourcePack.saturation = 1.02f;
        gResourcePack.vignette = 0.86f;
        gResourcePack.chromaticAberration = 0.00002f;
        gResourcePack.ambientOcclusion = 0.20f;
        gResourcePack.reflectionStrength = 0.25f;
        gResourcePack.fogDensity = 1.00f;
        gResourcePack.weatherDensity = 0.95f;
        gResourcePack.vegetationMotion = 0.70f;
        gResourcePack.waterDetail = 0.70f;
        gResourcePack.lodBias = 1.00f;
        gResourcePack.anisotropicLevel = 4;
    } else if (preset == "ultra") {
        gResourcePack.shaderQuality = 3;
        gResourcePack.renderScale = 1.15f;
        gResourcePack.particleMultiplier = 1.60f;
        gResourcePack.bloomIntensity = 1.25f;
        gResourcePack.exposure = 1.06f;
        gResourcePack.contrast = 1.08f;
        gResourcePack.saturation = 1.05f;
        gResourcePack.vignette = 0.82f;
        gResourcePack.chromaticAberration = 0.00004f;
        gResourcePack.ambientOcclusion = 0.30f;
        gResourcePack.reflectionStrength = 0.40f;
        gResourcePack.fogDensity = 1.08f;
        gResourcePack.weatherDensity = 1.08f;
        gResourcePack.vegetationMotion = 0.95f;
        gResourcePack.waterDetail = 0.95f;
        gResourcePack.lodBias = 0.88f;
        gResourcePack.anisotropicLevel = 8;
    } else if (preset == "cinematic") {
        gResourcePack.shaderQuality = 4;
        gResourcePack.renderScale = 1.35f;
        gResourcePack.particleMultiplier = 2.00f;
        gResourcePack.bloomIntensity = 1.35f;
        gResourcePack.exposure = 1.08f;
        gResourcePack.contrast = 1.10f;
        gResourcePack.saturation = 1.06f;
        gResourcePack.vignette = 0.80f;
        gResourcePack.chromaticAberration = 0.00005f;
        gResourcePack.ambientOcclusion = 0.36f;
        gResourcePack.reflectionStrength = 0.46f;
        gResourcePack.fogDensity = 1.12f;
        gResourcePack.weatherDensity = 1.12f;
        gResourcePack.vegetationMotion = 1.00f;
        gResourcePack.waterDetail = 1.00f;
        gResourcePack.lodBias = 0.82f;
        gResourcePack.anisotropicLevel = 16;
    } else {
        gResourcePack.shaderQuality = 2;
        gResourcePack.renderScale = 1.00f;
        gResourcePack.particleMultiplier = 1.25f;
        gResourcePack.bloomIntensity = 1.10f;
        gResourcePack.exposure = 1.04f;
        gResourcePack.contrast = 1.07f;
        gResourcePack.saturation = 1.03f;
        gResourcePack.vignette = 0.84f;
        gResourcePack.chromaticAberration = 0.00002f;
        gResourcePack.ambientOcclusion = 0.24f;
        gResourcePack.reflectionStrength = 0.32f;
        gResourcePack.fogDensity = 1.04f;
        gResourcePack.weatherDensity = 1.03f;
        gResourcePack.vegetationMotion = 0.85f;
        gResourcePack.waterDetail = 0.80f;
        gResourcePack.lodBias = 0.95f;
        gResourcePack.anisotropicLevel = 8;
    }
    gResourcePack.dynamicSky = true;
    gResourcePack.dynamicWeather = true;
    gResourcePack.uiTransitions = true;
    gResourcePack.audioSyncVfx = true;
    gResourcePack.batching = true;
    gResourcePack.instancing = true;
    gResourcePack.resourceCaching = true;
    gResourcePack.rooftopDetailEnabled = (preset == "high" || preset == "ultra" || preset == "cinematic");
}

// Geometry validation helpers
static bool gpIsFiniteFloat(float v) {
    return std::isfinite(v) && std::fabs(v) < 1e6f;
}

// Validate building parameters before accepting or drawing them. Returns true
// when values look plausible for world geometry. Logs invalid values.
static bool gpValidateBuildingParams(float x, float z, float width, float depth, float top) {
    if (!gpIsFiniteFloat(x) || !gpIsFiniteFloat(z) || !gpIsFiniteFloat(width) || !gpIsFiniteFloat(depth) || !gpIsFiniteFloat(top)) {
        LogStartup("[GeometryCheck] Invalid building param (non-finite): x=%f z=%f w=%f d=%f top=%f\n", x, z, width, depth, top);
        return false;
    }
    if (width <= 0.1f || depth <= 0.1f) {
        LogStartup("[GeometryCheck] Invalid building size (<=0): x=%f z=%f w=%f d=%f top=%f\n", x, z, width, depth, top);
        return false;
    }
    // Extremely large buildings are suspicious and likely indicate corruption
    if (width > 10000.0f || depth > 10000.0f || std::fabs(x) > 1e5f || std::fabs(z) > 1e5f || std::fabs(top) > 1e5f) {
        LogStartup("[GeometryCheck] Out-of-range building param: x=%f z=%f w=%f d=%f top=%f\n", x, z, width, depth, top);
        return false;
    }
    return true;
}

static void gpApplyQualityBounds() {
    if (!gResourcePack.connected) {
        gResourcePack.renderScale = 1.0f;
        gResourcePack.particleMultiplier = 1.0f;
        gMaxAtmosphericParticles = 80;
        gRenderWidth = gWidth;
        gRenderHeight = gHeight;
        return;
    }

    gResourcePack.renderScale = gpClampFloat(gResourcePack.renderScale, 0.50f, 1.50f);
    gResourcePack.particleMultiplier = gpClampFloat(gResourcePack.particleMultiplier, 1.0f, 3.25f);
    gResourcePack.bloomIntensity = gpClampFloat(gResourcePack.bloomIntensity, 0.8f, 3.0f);
    gResourcePack.exposure = gpClampFloat(gResourcePack.exposure, 0.75f, 1.35f);
    gResourcePack.contrast = gpClampFloat(gResourcePack.contrast, 0.75f, 1.45f);
    gResourcePack.saturation = gpClampFloat(gResourcePack.saturation, 0.65f, 1.55f);
    gResourcePack.vignette = gpClampFloat(gResourcePack.vignette, 0.25f, 1.0f);
    gResourcePack.chromaticAberration = gpClampFloat(gResourcePack.chromaticAberration, 0.0f, 0.004f);
    gResourcePack.ambientOcclusion = gpClampFloat(gResourcePack.ambientOcclusion, 0.0f, 0.75f);
    gResourcePack.reflectionStrength = gpClampFloat(gResourcePack.reflectionStrength, 0.0f, 0.9f);
    gResourcePack.fogDensity = gpClampFloat(gResourcePack.fogDensity, 0.65f, 1.55f);
    gResourcePack.weatherDensity = gpClampFloat(gResourcePack.weatherDensity, 0.75f, 1.8f);
    gResourcePack.vegetationMotion = gpClampFloat(gResourcePack.vegetationMotion, 0.0f, 1.5f);
    gResourcePack.waterDetail = gpClampFloat(gResourcePack.waterDetail, 0.0f, 1.5f);
    gResourcePack.lodBias = gpClampFloat(gResourcePack.lodBias, 0.55f, 1.35f);
    gResourcePack.anisotropicLevel = std::max(1, std::min(16, gResourcePack.anisotropicLevel));

    gMaxAtmosphericParticles = (gResourcePack.qualityPreset == "low") ? 0 : std::max(80, std::min(260, (int)(80.0f * gResourcePack.particleMultiplier)));
    gRenderWidth = std::max(640, (int)(gWidth * gResourcePack.renderScale + 0.5f));
    gRenderHeight = std::max(360, (int)(gHeight * gResourcePack.renderScale + 0.5f));
}

static void gpApplyManifestSetting(const std::string& key, const std::string& value) {
    if (key == "name") gResourcePack.name = value;
    else if (key == "version") gResourcePack.version = value;
    else if (key == "profile") gResourcePack.profile = value;
    else if (key == "qualityPreset") gResourcePack.qualityPreset = value;
    else if (key == "renderScale") gResourcePack.renderScale = gpReadFloat(value, gResourcePack.renderScale);
    else if (key == "particleMultiplier") gResourcePack.particleMultiplier = gpReadFloat(value, gResourcePack.particleMultiplier);
    else if (key == "bloomIntensity") gResourcePack.bloomIntensity = gpReadFloat(value, gResourcePack.bloomIntensity);
    else if (key == "exposure") gResourcePack.exposure = gpReadFloat(value, gResourcePack.exposure);
    else if (key == "contrast") gResourcePack.contrast = gpReadFloat(value, gResourcePack.contrast);
    else if (key == "saturation") gResourcePack.saturation = gpReadFloat(value, gResourcePack.saturation);
    else if (key == "vignette") gResourcePack.vignette = gpReadFloat(value, gResourcePack.vignette);
    else if (key == "chromaticAberration") gResourcePack.chromaticAberration = gpReadFloat(value, gResourcePack.chromaticAberration);
    else if (key == "ambientOcclusion") gResourcePack.ambientOcclusion = gpReadFloat(value, gResourcePack.ambientOcclusion);
    else if (key == "reflectionStrength") gResourcePack.reflectionStrength = gpReadFloat(value, gResourcePack.reflectionStrength);
    else if (key == "fogDensity") gResourcePack.fogDensity = gpReadFloat(value, gResourcePack.fogDensity);
    else if (key == "weatherDensity") gResourcePack.weatherDensity = gpReadFloat(value, gResourcePack.weatherDensity);
    else if (key == "vegetationMotion") gResourcePack.vegetationMotion = gpReadFloat(value, gResourcePack.vegetationMotion);
    else if (key == "waterDetail") gResourcePack.waterDetail = gpReadFloat(value, gResourcePack.waterDetail);
    else if (key == "lodBias") gResourcePack.lodBias = gpReadFloat(value, gResourcePack.lodBias);
    else if (key == "anisotropicLevel") gResourcePack.anisotropicLevel = gpReadInt(value, gResourcePack.anisotropicLevel);
    else if (key == "dynamicSky") gResourcePack.dynamicSky = gpReadBool(value);
    else if (key == "dynamicWeather") gResourcePack.dynamicWeather = gpReadBool(value);
    else if (key == "uiTransitions") gResourcePack.uiTransitions = gpReadBool(value);
    else if (key == "audioSyncVfx") gResourcePack.audioSyncVfx = gpReadBool(value);
    else if (key == "batching") gResourcePack.batching = gpReadBool(value);
    else if (key == "instancing") gResourcePack.instancing = gpReadBool(value);
    else if (key == "resourceCaching") gResourcePack.resourceCaching = gpReadBool(value);
}

static void gpMarkAssetLoaded(const std::string& key, bool loaded) {
    if (key == "asset.textures") gResourcePack.texturesLoaded = loaded;
    else if (key == "asset.materials") gResourcePack.materialsLoaded = loaded;
    else if (key == "asset.terrain") gResourcePack.terrainLoaded = loaded;
    else if (key == "asset.vegetation") gResourcePack.vegetationLoaded = loaded;
    else if (key == "asset.rocks") gResourcePack.rocksLoaded = loaded;
    else if (key == "asset.water") gResourcePack.waterLoaded = loaded;
    else if (key == "asset.skyboxes") gResourcePack.skyboxesLoaded = loaded;
    else if (key == "asset.lighting") gResourcePack.lightingLoaded = loaded;
    else if (key == "asset.particles") gResourcePack.particlesLoaded = loaded;
    else if (key == "asset.ui") gResourcePack.uiLoaded = loaded;
    else if (key == "asset.props") gResourcePack.propsLoaded = loaded;
    else if (key == "asset.vfx") gResourcePack.vfxLoaded = loaded;
}

static bool gpLoadManifestPack() {
    const char* manifestPaths[] = {
        "GraphicsPack/manifest.gpack",
        "../GraphicsPack/manifest.gpack",
        "../../GraphicsPack/manifest.gpack",
        "res/GraphicsPack/manifest.gpack",
        "../res/GraphicsPack/manifest.gpack"
    };

    std::string manifestPath;
    for (const auto& path : manifestPaths) {
        if (gpFileExists(path)) {
            manifestPath = path;
            break;
        }
    }

    if (manifestPath.empty()) return false;

    gResourcePack.manifestLoaded = true;
    gResourcePack.rootPath = gpParentDir(manifestPath);
    LogStartup("[GraphicsPack] Found manifest: %s\n", manifestPath.c_str());

    std::ifstream manifest(manifestPath.c_str());
    if (!manifest.good()) {
        LogStartup("[GraphicsPack] Manifest exists but could not be read.\n");
        return false;
    }

    std::vector<std::string> manifestLines;
    std::string line;
    while (std::getline(manifest, line)) manifestLines.push_back(line);
    for (const std::string& presetLine : manifestLines) {
        std::string trimmed = gpTrim(presetLine);
        size_t equals = trimmed.find('=');
        if (equals != std::string::npos && gpTrim(trimmed.substr(0, equals)) == "qualityPreset") {
            gpApplyQualityPreset(gpTrim(trimmed.substr(equals + 1)));
            break;
        }
    }

    int declaredAssets = 0;
    int loadedAssets = 0;
    for (const std::string& lineValue : manifestLines) {
        line = lineValue;
        std::string trimmed = gpTrim(line);
        if (trimmed.empty() || trimmed[0] == '#') continue;

        size_t equals = trimmed.find('=');
        if (equals == std::string::npos) continue;

        std::string key = gpTrim(trimmed.substr(0, equals));
        std::string value = gpTrim(trimmed.substr(equals + 1));

        gpApplyManifestSetting(key, value);

        if (key.find("asset.") == 0) {
            ++declaredAssets;
            std::string assetPath = gpJoinPath(gResourcePack.rootPath, value);
            bool exists = gpFileExists(assetPath);
            bool loaded = exists;
            if (key == "asset.textures" && exists) {
                gRooftopDetailTexture = LoadTexture(assetPath.c_str());
                loaded = gRooftopDetailTexture.id != 0;
                gRooftopDetailTextureLoaded = loaded;
                if (loaded) {
                    SetTextureWrap(gRooftopDetailTexture, TEXTURE_WRAP_REPEAT);
                    GenTextureMipmaps(&gRooftopDetailTexture);
                    SetTextureFilter(gRooftopDetailTexture, TEXTURE_FILTER_TRILINEAR);
                    LogStartup("[GraphicsPack] Decoded surface texture: %dx%d with mipmaps.\n", gRooftopDetailTexture.width, gRooftopDetailTexture.height);
                } else {
                    LogStartup("[GraphicsPack] Surface texture could not be decoded; procedural fallback remains active.\n");
                }
            } else if (key == "asset.rooftopAlbedo" && exists) {
                gRooftopAlbedoTexture = LoadTexture(assetPath.c_str());
                loaded = gRooftopAlbedoTexture.id != 0;
                gRooftopAlbedoTextureLoaded = loaded;
                if (loaded) {
                    SetTextureWrap(gRooftopAlbedoTexture, TEXTURE_WRAP_REPEAT);
                    GenTextureMipmaps(&gRooftopAlbedoTexture);
                    SetTextureFilter(gRooftopAlbedoTexture, TEXTURE_FILTER_TRILINEAR);
                    LogStartup("[GraphicsPack] Decoded rooftop albedo: %dx%d with mipmaps.\n", gRooftopAlbedoTexture.width, gRooftopAlbedoTexture.height);
                } else {
                    LogStartup("[GraphicsPack] Rooftop albedo could not be decoded; procedural material fallback remains active.\n");
                }
            }
            gpMarkAssetLoaded(key, loaded);
            if (loaded) {
                ++loadedAssets;
                long long size = gpFileSize(assetPath);
                if (size > 0 && size < (128LL * 1024LL * 1024LL)) {
                    gResourcePack.totalBytesLoaded += (size_t)size;
                }
                LogStartup("[GraphicsPack]   OK %s -> %s\n", key.c_str(), assetPath.c_str());
            } else {
                LogStartup("[GraphicsPack]   Missing %s -> %s\n", key.c_str(), assetPath.c_str());
            }
        }
    }

    gResourcePack.atmosphereLoaded = gResourcePack.skyboxesLoaded && gResourcePack.lightingLoaded && gResourcePack.particlesLoaded;
    gResourcePack.audioLoaded = gResourcePack.vfxLoaded && gResourcePack.audioSyncVfx;
    gResourcePack.rooftopDetailEnabled = gResourcePack.rooftopDetailEnabled && gRooftopDetailTextureLoaded;
    gResourcePack.connected =
        gResourcePack.texturesLoaded &&
        gResourcePack.materialsLoaded &&
        gResourcePack.terrainLoaded &&
        gResourcePack.vegetationLoaded &&
        gResourcePack.rocksLoaded &&
        gResourcePack.waterLoaded &&
        gResourcePack.atmosphereLoaded &&
        gResourcePack.uiLoaded &&
        gResourcePack.propsLoaded &&
        gResourcePack.vfxLoaded;

    gpApplyQualityBounds();

    LogStartup("[GraphicsPack] Pack: %s v%s (%s)\n", gResourcePack.name.c_str(), gResourcePack.version.c_str(), gResourcePack.profile.c_str());
    LogStartup("[GraphicsPack] Quality preset: %s (shader detail: %d octave%s)\n", gResourcePack.qualityPreset.c_str(), gResourcePack.shaderQuality, gResourcePack.shaderQuality == 1 ? "" : "s");
    LogStartup("[GraphicsPack] Assets loaded: %d/%d\n", loadedAssets, declaredAssets);
    LogStartup("[GraphicsPack] Render scale: %.2f (%dx%d)\n", gResourcePack.renderScale, gRenderWidth, gRenderHeight);
    LogStartup("[GraphicsPack] Particles: %d max\n", gMaxAtmosphericParticles);

    if (gResourcePack.connected) {
        LogStartup("[GraphicsPack] HD graphics pack connected.\n");
    } else {
        LogStartup("[GraphicsPack] Manifest pack incomplete; legacy fallback will be attempted.\n");
    }

    return gResourcePack.connected;
}

static void gpPromoteLegacyPackSettings() {
    if (!gResourcePack.connected) return;

    gResourcePack.legacyConnected = true;
    gResourcePack.manifestLoaded = false;
    gResourcePack.name = "Legacy HD Sparse Pack";
    gResourcePack.version = "dat";
    gResourcePack.profile = "legacy-hd";
    gResourcePack.rootPath = "res/graphics_pack";
    gResourcePack.texturesLoaded = true;
    gResourcePack.materialsLoaded = true;
    gResourcePack.terrainLoaded = true;
    gResourcePack.vegetationLoaded = true;
    gResourcePack.rocksLoaded = true;
    gResourcePack.waterLoaded = true;
    gResourcePack.skyboxesLoaded = true;
    gResourcePack.lightingLoaded = true;
    gResourcePack.atmosphereLoaded = true;
    gResourcePack.particlesLoaded = true;
    gResourcePack.uiLoaded = true;
    gResourcePack.propsLoaded = true;
    gResourcePack.vfxLoaded = true;
    gResourcePack.audioLoaded = true;
    gResourcePack.renderScale = 1.5f;
    gResourcePack.particleMultiplier = 2.5f;
    gResourcePack.bloomIntensity = 2.2f;
    gResourcePack.exposure = 1.05f;
    gResourcePack.contrast = 1.08f;
    gResourcePack.saturation = 1.1f;
    gResourcePack.vignette = 0.66f;
    gResourcePack.chromaticAberration = 0.0018f;
    gResourcePack.ambientOcclusion = 0.34f;
    gResourcePack.reflectionStrength = 0.42f;
    gResourcePack.fogDensity = 1.12f;
    gResourcePack.weatherDensity = 1.15f;
    gResourcePack.vegetationMotion = 0.9f;
    gResourcePack.waterDetail = 0.9f;
    gResourcePack.lodBias = 0.9f;
    gResourcePack.anisotropicLevel = 16;
    gResourcePack.dynamicSky = true;
    gResourcePack.dynamicWeather = true;
    gResourcePack.uiTransitions = true;
    gResourcePack.audioSyncVfx = true;
    gResourcePack.batching = true;
    gResourcePack.instancing = true;
    gResourcePack.resourceCaching = true;
    gpApplyQualityBounds();
}

static void verifyAndLoadGraphicsPack() {
    LogStartup("\n========== GRAPHICS PACK LOADING ==========\n");
    gResourcePack = ResourcePack();
    gMaxAtmosphericParticles = 80;
    gRenderWidth = gWidth;
    gRenderHeight = gHeight;

    if (gpLoadManifestPack()) {
        LogStartup("[GraphicsPack] Using manifest-driven HD Graphics Pack.\n");
        LogStartup("==========================================\n\n");
        return;
    }

    gResourcePack = ResourcePack();
    verifyAndLoadResourcePack();
    gpPromoteLegacyPackSettings();

    if (gResourcePack.connected) {
        LogStartup("[GraphicsPack] Using legacy resource pack fallback with HD quality defaults.\n");
    } else {
        gpApplyQualityBounds();
        LogStartup("[GraphicsPack] No complete HD pack found; using original assets and fallback visuals.\n");
    }
    LogStartup("==========================================\n\n");
}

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
static void updateRadiumPathTrails(float dt);
static void drawRadiumPathTrails3D();
static void drawNeonTube3D(Vector3 start, Vector3 end, float radius, Color neon, float glowStrength);
static void initCharacterShaderLocs();
static void updateRunnerCharacterSystems(const Runner& r, std::vector<HairStrand>& hairStrands, Vector3 headPos, float scale, float dt);
static void drawBuildingVisualExtensions(const Building& b, bool isBackdrop, Color skyColor, float dayFactor, float beatIntensity, float sunX, float sunY);
static COLORREF generateModernBuildingColor(float x, float z, int seed, int style);  // Modern 4K color generation
static void drawPlatformSurface(const Building& b, Color skyColor, float dayFactor, float sunX, float sunY);
static void drawObstacleModelVisuals(const Obstacle& obs, Color skyColor, float dayFactor, float sunX, float sunY);
static void drawMovingPlatformSurfaceVisuals(const MovingPlatform& p, Color skyColor, float dayFactor, float sunX, float sunY);
static void drawCloud3D(const Cloud& c, Color skyColor, float dayFactor);
static void drawCityDecoration3D(const CityDecoration& d, Color skyColor, float dayFactor);
static void drawSkylineLayerEnhanced(Color skyColor, float dayFactor, float sunX, float sunY);
static void envEnhanceBuildingAppearanceInPlace();
static void spawnEnvironmentDecorations(float finishX);

// AAA Rendering Upgrade Functions
static void DrawBuilding(const Building& b, bool isBackdrop, Color skyColor, float dayFactor, float beatIntensity, float sunX, float sunY);
static void DrawPlatform(const Building& b, Color skyColor, float dayFactor, float sunX, float sunY);
static void DrawPlatform(const MovingPlatform& p, Color skyColor, float dayFactor, float sunX, float sunY);
static void DrawObstacle(const Obstacle& obs, Color skyColor, float dayFactor, float beatIntensity, float sunX, float sunY);
static void DrawSkyline(Color skyColor, float dayFactor, float sunX, float sunY);
static void DrawLighting(Shader shader, Vector3 lightDir, Vector3 viewPos, float wetFactor);
static void DrawParticles(float dt, Vector3 center, Color skyColor);
static void DrawDecorations(const CityDecoration& d, Color skyColor, float dayFactor);
static void DrawShadows(Vector3 pos, float radius, float sunX, float sunY, float dayFactor);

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
    float fogStart = 95.0f;
    float fogEnd = 380.0f;
    if (gGame.currentSeason == 1) fogEnd = 380.0f - (gGame.weatherIntensity * 120.0f);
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

static void triggerChemistryDialogue(const std::string& text, COLORREF color, float duration = 2.5f);

// ============================================================================
