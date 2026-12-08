// WEATHER AND ATMOSPHERIC PARTICLES
// ============================================================================
struct AtmosphericParticle {
    Vector3 position;
    Vector3 velocity;
    Color color;
    float size;
    float life;
};
static const int MAX_ATMOSPHERIC_PARTICLES_LIMIT = 300;
static AtmosphericParticle gAtmosphericParticles[MAX_ATMOSPHERIC_PARTICLES_LIMIT];

static void initAtmosphericParticles() {
    Color palette[6] = {
        {255, 182, 92, 255},
        {132, 222, 255, 255},
        {255, 92, 152, 255},
        {210, 255, 162, 255},
        {95, 140, 255, 255},
        {255, 240, 200, 255}
    };

    for (int i = 0; i < gMaxAtmosphericParticles; i++) {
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
        gAtmosphericParticles[i].color = palette[rand() % 6];
        gAtmosphericParticles[i].size = 0.03f + (float)(rand() % 5) * 0.018f;
        gAtmosphericParticles[i].life = (float)(rand() % 100) * 0.01f;
    }
}

static void updateAndRenderAtmosphericParticles(float dt, Vector3 center, Color skyColor) {
    for (int i = 0; i < gMaxAtmosphericParticles; i++) {
        gAtmosphericParticles[i].position.x += gAtmosphericParticles[i].velocity.x * dt;
        gAtmosphericParticles[i].position.y += gAtmosphericParticles[i].velocity.y * dt;
        gAtmosphericParticles[i].position.z += gAtmosphericParticles[i].velocity.z * dt;
        gAtmosphericParticles[i].position.z += std::sin(gGame.time * 2.0f + i) * 0.02f;

        bool respawn = false;
        if (gActiveVisualStyle == 0 || gActiveVisualStyle == 2) {
            // Embers / ash float up and to the left
            if (gAtmosphericParticles[i].position.y > center.y + 20.0f || gAtmosphericParticles[i].position.x < center.x - 20.0f) {
                respawn = true;
            }
        } else {
            // Rain falls down and to the left
            if (gAtmosphericParticles[i].position.y < -12.0f || gAtmosphericParticles[i].position.x < center.x - 20.0f) {
                respawn = true;
            }
        }

        if (respawn) {
            gAtmosphericParticles[i].position.x = center.x + 50.0f + (float)(rand() % 30);
            gAtmosphericParticles[i].position.z = center.z + (float)(rand() % 30 - 15);
            gAtmosphericParticles[i].life = 1.0f + (float)(rand() % 10) * 0.1f;
            
            if (gActiveVisualStyle == 0 || gActiveVisualStyle == 2) {
                // Volcanic / Megacity: spawn from bottom/mid level
                gAtmosphericParticles[i].position.y = center.y - 8.0f - (float)(rand() % 10);
                gAtmosphericParticles[i].velocity = {
                    -2.0f - (float)(rand() % 15) * 0.08f,
                    1.5f + (float)(rand() % 25) * 0.08f,
                    (float)(rand() % 20 - 10) * 0.03f
                };
                gAtmosphericParticles[i].color = (i % 2 == 0) ? Color{255, 120, 20, 255} : Color{110, 110, 115, 255};
            } else {
                // Tsunami / Stormfall: falling rain from top
                gAtmosphericParticles[i].position.y = center.y + 18.0f + (float)(rand() % 10);
                gAtmosphericParticles[i].velocity = {
                    -6.0f - (float)(rand() % 20) * 0.1f,
                    -16.0f - (float)(rand() % 20) * 0.15f,
                    (float)(rand() % 20 - 10) * 0.04f
                };
                gAtmosphericParticles[i].color = Color{130, 150, 195, 255};
            }
        }

        float dist = Vector3Distance(center, gAtmosphericParticles[i].position);
        COLORREF foggedCol = applyFog(RGB(gAtmosphericParticles[i].color.r, gAtmosphericParticles[i].color.g, gAtmosphericParticles[i].color.b), dist, RGB(skyColor.r, skyColor.g, skyColor.b));
        Color particleColor = GdiToRaylibColor(foggedCol);
        particleColor.a = (unsigned char)(100 + (int)(gAtmosphericParticles[i].size * 120.0f));

        float size = gAtmosphericParticles[i].size;
        if (gActiveVisualStyle == 0 || gActiveVisualStyle == 2) {
            // Embers and Ash
            bool isEmber = (i % 2 == 0);
            if (isEmber) {
                // Glow orange/yellow
                particleColor = Color{255, (unsigned char)(110 + (int)(gAtmosphericParticles[i].life * 80.0f)), 25, 255};
            }
            DrawSphere(gAtmosphericParticles[i].position, size * (isEmber ? 1.5f : 0.8f), particleColor);
        } else {
            // Rain Streaks
            Vector3 startPos = gAtmosphericParticles[i].position;
            Vector3 endPos = {
                startPos.x + gAtmosphericParticles[i].velocity.x * 0.02f,
                startPos.y + gAtmosphericParticles[i].velocity.y * 0.02f,
                startPos.z + gAtmosphericParticles[i].velocity.z * 0.02f
            };
            DrawLine3D(startPos, endPos, particleColor);
        }
    }
}

#include <map>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>
#include <io.h>

// --- Audio DSP for Dynamic Low-Pass Filtering, Reverb and Muffling ---
static float g_AudioOcclusionAmount = 0.0f; // 0.0 = full clarity, 1.0 = heavy occlusion
static float g_AudioCutoffTarget = 1.0f;    // Target cutoff factor (1.0 = clear, 0.3 = muffled menu vibe)
static float g_AudioCutoffCurrent = 1.0f;   // Smoothed cutoff factor
static float dspPrevL = 0.0f;
static float dspPrevR = 0.0f;

static void CustomAudioMixedProcessor(void *bufferData, unsigned int frames) {
    float *samples = (float *)bufferData;
    // Smooth transition towards cutoff target
    g_AudioCutoffCurrent += (g_AudioCutoffTarget - g_AudioCutoffCurrent) * 0.05f;
    float effectiveOcclusion = std::max(g_AudioOcclusionAmount, 1.0f - g_AudioCutoffCurrent);

    for (unsigned int i = 0; i < frames; i++) {
        float sampleL = samples[i * 2];
        float sampleR = samples[i * 2 + 1];

        // Dynamic Low-Pass Filter for Menu Muffling & Occlusion
        if (effectiveOcclusion > 0.001f) {
            float alpha = 1.0f - (effectiveOcclusion * 0.92f);
            sampleL = dspPrevL + alpha * (sampleL - dspPrevL);
            sampleR = dspPrevR + alpha * (sampleR - dspPrevR);
            dspPrevL = sampleL;
            dspPrevR = sampleR;
        } else {
            dspPrevL = sampleL;
            dspPrevR = sampleR;
        }

        // Soft-knee limiter preventing digital wrapping/distortion under heavy load
        sampleL = std::tanh(sampleL * 1.05f) * 0.95f;
        sampleR = std::tanh(sampleR * 1.05f) * 0.95f;

        samples[i * 2] = sampleL;
        samples[i * 2 + 1] = sampleR;
    }
}

enum class AudioState {
    Menu = 0,
    OpenWorld,
    Exploration,
    Mission,
    Action,
    HighIntensity,
    EmotionalCinematic,
    MissionComplete,
    Pause
};

struct AudioManager {
    float dialogueCooldown = 0.0f;
    bool audioDeviceReady = false;
    bool hdAudioPackReady = false;
    bool audioMuted = false;
    float masterVolume = 1.0f;
    float musicVolume = 0.85f;
    float ambientVolume = 0.70f;
    float sfxVolume = 0.95f;
    float voiceVolume = 0.90f;
    float uiVolume = 0.90f;
    float voiceDuckTimer = 0.0f;
    float sfxDuckTimer = 0.0f;
    float loadingMusicTimer = 2.2f;
    int maxCachedSounds = 96;
    std::string activeCharacterVoicePath;
    std::string activeCharacterVoiceLineId;

    // Footstep sounds
    Sound sfxFootConcrete;
    Sound sfxFootGrass;
    Sound sfxFootDirt;
    Sound sfxFootMetal;
    Sound sfxFootWood;
    Sound sfxFootWater;

    // AAA Multi-Sample Footsteps (4 variations each to eliminate repetition)
    Sound sfxFootConcreteVar[4];
    Sound sfxFootGrassVar[4];
    Sound sfxFootDirtVar[4];
    Sound sfxFootMetalVar[4];
    Sound sfxFootWoodVar[4];
    Sound sfxFootWaterVar[4];
    int lastFootstepIdx = -1;

    // Hard landing impact
    Sound sfxCharLandHard;

    // AAA UI Sounds
    Sound sfxUiSelect;
    Sound sfxUiConfirm;
    Sound sfxUiBack;
    Sound sfxUiToggle;
    Sound sfxUiNotification;
    Sound sfxUiPause;
    Sound sfxUiResume;

    // AAA Motifs and Themes
    Music mMotifNaya;
    Music mMotifSol;
    Music mMotifKite;
    Music mMotifDuet;
    Music mEmotionalTheme;
    float volMotifNaya = 0.0f;
    float volMotifSol = 0.0f;
    float volMotifKite = 0.0f;
    float volMotifDuet = 0.0f;
    float volEmotionalTheme = 0.0f;

    // Stingers & Rooftop Ambience
    Sound sfxStingerMissionStart;
    Sound sfxStingerMissionWin;
    Music mRooftopMachinery;
    Sound sfxCitySiren;
    Sound sfxCityHorn;
    float volRooftopMachinery = 0.0f;
    float cityAmbienceCooldown = 15.0f;

    // Adaptive Audio State
    AudioState currentAudioState = AudioState::Menu;
    AudioState targetAudioState = AudioState::Menu;
    float impactDuckTimer = 0.0f;

    // Player motion sounds
    Sound sfxCharJump;
    Sound sfxCharLand;
    Sound sfxCharBreath;
    Sound sfxWindRush;

    // Cache for loaded sounds
    std::map<std::string, Sound> soundCache;
    std::map<std::string, float> soundLastUsed;

    // Music streams
    Music mExploration;
    Music mTension;
    Music mCombat;
    Music mChase;
    Music mVictory;
    Music mFailure;

    // Dynamic Music Stems
    Music mStemAtmosphere;
    Music mStemPercussion;
    Music mStemBass;
    Music mStemMelody;
    Music mStemRhythm;
    Music mStemIntensity;

    // New SFX
    Sound sfxSprintAccel;
    Sound sfxVaultImpact;
    Sound sfxSlideLoop;
    Sound sfxWallRun;

    // Ambient loops
    Music mUrban;
    Music mResidential;
    Music mIndustrial;
    Music mRural;
    Music mWater;
    Music mForest;
    Music mCave;
    Music mBirds;

    // Weather
    Music mRain;
    Music mWind;

    // Day/Night Extra
    Music mCrickets;

    // Player engine
    Music mPlayerEngine;
    int playerEngineType = -1; // 0=sports, 1=truck, 2=sedan

    // Traffic engines
    Music mTrafficEngines[3];
    bool trafficEngineActive[3];
    int trafficEngineVehId[3]; // We can track index in gTrafficCars / gPoliceVehicles
    bool trafficEngineIsPolice[3];
    float trafficEngineVolume[3] = {0.0f, 0.0f, 0.0f};

    // Curated instrumental playlist for exploration and mission states.
    static const int MAX_PLAYLIST_TRACKS = 12;
    Music playlist[MAX_PLAYLIST_TRACKS];
    int playlistCount = 0;
    int playlistCurrent = 0;
    bool playlistPlaying = false;
    bool playlistSkipRequested = false;
    float playlistCrossfadeTimer = 0.0f;
    Music mLoading;
    Music mMenuTheme;

    // Track volumes for crossfading
    float volExploration = 0.0f;
    float volTension = 0.0f;
    float volCombat = 0.0f;
    float volChase = 0.0f;
    
    float volStemAtmosphere = 0.0f;
    float volStemPercussion = 0.0f;
    float volStemBass = 0.0f;
    float volStemMelody = 0.0f;
    float volStemRhythm = 0.0f;
    float volStemIntensity = 0.0f;
    float volMenu = 0.0f;
    float volPlaylist = 0.0f;
    float volLoading = 0.0f;

    float volUrban = 0.0f;
    float volResidential = 0.0f;
    float volIndustrial = 0.0f;
    float volRural = 0.0f;
    float volWater = 0.0f;
    float volForest = 0.0f;
    float volCave = 0.0f;
    float volBirds = 0.0f;

    float volRain = 0.0f;
    float volCrickets = 0.0f;
    float musicDucking = 1.0f;
    float ambientDucking = 1.0f;

    static bool FileExists(const std::string& path) {
        return _access(path.c_str(), 4) == 0;
    }

    static std::string NormalizeAudioPath(const std::string& soundFile) {
        if (soundFile.rfind("AudioPack/", 0) == 0 || soundFile.rfind("Sfx/", 0) == 0 || soundFile.rfind("res/", 0) == 0) {
            return soundFile;
        }
        std::string candidate = "AudioPack/SFX/UI/" + soundFile;
        if (FileExists(candidate)) return candidate;
        candidate = "AudioPack/SFX/Movement/" + soundFile;
        if (FileExists(candidate)) return candidate;
        candidate = "AudioPack/SFX/Footsteps/" + soundFile;
        if (FileExists(candidate)) return candidate;
        candidate = "AudioPack/Ambience/" + soundFile;
        if (FileExists(candidate)) return candidate;
        candidate = "AudioPack/Weather/" + soundFile;
        if (FileExists(candidate)) return candidate;
        candidate = "AudioPack/Music/" + soundFile;
        if (FileExists(candidate)) return candidate;

        // Some story shots use short authored cue names that were never
        // shipped as standalone files. Reuse the matching included ambience
        // and pulse cues so these cinematic beats remain audible.
        if (soundFile == "rain.wav" && FileExists("Sfx/rain_loop.wav")) {
            return "Sfx/rain_loop.wav";
        }
        if (soundFile == "heartbeat.wav" && FileExists("Sfx/neon_pulse_duet_hearts.wav")) {
            return "Sfx/neon_pulse_duet_hearts.wav";
        }
        return std::string("Sfx/") + soundFile;
    }

    float EffectiveVolume(float base, float categoryVolume) const {
        if (!audioDeviceReady || audioMuted) return 0.0f;
        return clampf(base * categoryVolume * masterVolume, 0.0f, 1.0f);
    }

    float MusicVolume(float base) const {
        return EffectiveVolume(base, musicVolume) * musicDucking;
    }

    float AmbientVolume(float base) const {
        return EffectiveVolume(base, ambientVolume) * ambientDucking;
    }

    void updateAudioDucking(float dt) {
        voiceDuckTimer = std::max(0.0f, voiceDuckTimer - dt);
        sfxDuckTimer = std::max(0.0f, sfxDuckTimer - dt);
        impactDuckTimer = std::max(0.0f, impactDuckTimer - dt);
        float targetMusicDucking = (voiceDuckTimer > 0.0f) ? 0.55f : 1.0f;
        if (impactDuckTimer > 0.0f) targetMusicDucking *= 0.75f;
        float targetAmbientDucking = (voiceDuckTimer > 0.0f) ? 0.70f : 1.0f;
        musicDucking = approach(musicDucking, targetMusicDucking, dt * 6.0f);
        ambientDucking = approach(ambientDucking, targetAmbientDucking, dt * 5.0f);
    }

    void PruneSoundCache(const std::string& preservePath = std::string()) {
        if (soundCache.size() <= (size_t)maxCachedSounds) return;
        std::vector<std::pair<float, std::string>> sounds;
        for (const auto& entry : soundLastUsed) {
            if (entry.first == preservePath) continue;
            auto cached = soundCache.find(entry.first);
            if (cached == soundCache.end()) continue;
            if (IsSoundReady(cached->second) && IsSoundPlaying(cached->second)) continue;
            sounds.emplace_back(entry.second, entry.first);
        }
        std::sort(sounds.begin(), sounds.end());
        while (soundCache.size() > (size_t)maxCachedSounds && !sounds.empty()) {
            const std::string& oldestPath = sounds.front().second;
            auto it = soundCache.find(oldestPath);
            if (it != soundCache.end()) {
                UnloadSoundSafe(it->second);
                soundCache.erase(it);
            }
            soundLastUsed.erase(oldestPath);
            sounds.erase(sounds.begin());
        }
    }

    Sound& GetCachedSound(const std::string& path) {
        std::string normalized = NormalizeAudioPath(path);
        auto it = soundCache.find(normalized);
        if (it == soundCache.end()) {
            Sound sound = LoadSoundSafe(normalized);
            it = soundCache.emplace(normalized, sound).first;
        }
        soundLastUsed[normalized] = gGame.time;
        // Keep the just-requested sound valid even when the cache is over its
        // limit. Also avoid unloading any one-shot that is still playing.
        PruneSoundCache(normalized);
        return it->second;
    }

    void PlaySpatialSound(Sound& sound, Vec3 sourcePos, float baseVol, float pitch = 1.0f) {
        if (!IsSoundReady(sound)) return;

        float dx = sourcePos.x - gCamPos.x;
        float dy = sourcePos.y - gCamPos.y;
        float dz = sourcePos.z - gCamPos.z;
        float dist = sqrtf(dx*dx + dy*dy + dz*dz);
        if (dist > 160.0f) return;

        float vol = EffectiveVolume(baseVol / (1.0f + dist * 0.04f), sfxVolume);
        float pan = 0.5f + 0.5f * (dx / (dist + 0.01f));
        SetSoundVolume(sound, vol);
        SetSoundPitch(sound, pitch);
        SetSoundPan(sound, clampf(pan, 0.0f, 1.0f));
        PlaySound(sound);
    }

    int stepCounter = 0;
    void PlayFootstepSFX(const std::string& surfaceType, Vec3 sourcePos, float speed, float heartRate) {
        Sound* soundBank = sfxFootConcreteVar;
        if (surfaceType == "grass") soundBank = sfxFootGrassVar;
        else if (surfaceType == "dirt") soundBank = sfxFootDirtVar;
        else if (surfaceType == "metal") soundBank = sfxFootMetalVar;
        else if (surfaceType == "wood") soundBank = sfxFootWoodVar;
        else if (surfaceType == "water") soundBank = sfxFootWaterVar;

        int pick = rand() % 4;
        if (pick == lastFootstepIdx) pick = (pick + 1) % 4;
        lastFootstepIdx = pick;

        Sound* sound = &soundBank[pick];
        if (!sound || !IsSoundReady(*sound)) {
            if (surfaceType == "grass") sound = &sfxFootGrass;
            else if (surfaceType == "dirt") sound = &sfxFootDirt;
            else if (surfaceType == "metal") sound = &sfxFootMetal;
            else if (surfaceType == "wood") sound = &sfxFootWood;
            else if (surfaceType == "water") sound = &sfxFootWater;
            else sound = &sfxFootConcrete;
        }
        if (!sound || !IsSoundReady(*sound)) return;

        stepCounter++;
        float baseVol = clampf(0.28f + std::min(speed / 22.0f, 1.0f) * 0.35f + (heartRate - 70.0f) / 140.0f * 0.10f, 0.25f, 0.80f);
        float pitch = clampf(0.94f + (rand() % 20 - 10) * 0.005f + std::min(speed / 22.0f, 1.0f) * 0.08f, 0.85f, 1.20f);
        float footPanTweak = (stepCounter % 2 == 0) ? -0.05f : 0.05f;

        float dx = sourcePos.x - gCamPos.x;
        float dy = sourcePos.y - gCamPos.y;
        float dz = sourcePos.z - gCamPos.z;
        float dist = sqrtf(dx*dx + dy*dy + dz*dz);
        if (dist > 160.0f) return;

        float vol = EffectiveVolume(baseVol / (1.0f + dist * 0.04f), sfxVolume);
        float pan = clampf(0.5f + 0.5f * (dx / (dist + 0.01f)) + footPanTweak, 0.05f, 0.95f);
        SetSoundVolume(*sound, vol);
        SetSoundPitch(*sound, pitch);
        SetSoundPan(*sound, pan);
        PlaySound(*sound);
    }

    void PlayLandingSFX(Vec3 sourcePos, float impactStrength, bool isHard = false) {
        if (isHard && IsSoundReady(sfxCharLandHard)) {
            float vol = clampf(0.65f + impactStrength * 0.35f, 0.65f, 1.0f);
            float pitch = clampf(0.95f + (rand() % 10 - 5) * 0.01f, 0.88f, 1.10f);
            PlaySpatialSound(sfxCharLandHard, sourcePos, vol, pitch);
            impactDuckTimer = 0.30f;
            voiceDuckTimer = std::max(voiceDuckTimer, 0.30f);
            return;
        }
        if (!IsSoundReady(sfxCharLand)) return;
        float vol = clampf(0.35f + impactStrength * 0.45f, 0.35f, 1.0f);
        float pitch = clampf(0.9f + impactStrength * 0.18f, 0.88f, 1.22f);
        PlaySpatialSound(sfxCharLand, sourcePos, vol, pitch);
        voiceDuckTimer = std::max(voiceDuckTimer, 0.15f);
    }

    void PlayUISelect() {
        if (IsSoundReady(sfxUiSelect)) {
            SetSoundVolume(sfxUiSelect, EffectiveVolume(0.70f, uiVolume));
            SetSoundPitch(sfxUiSelect, 1.0f);
            SetSoundPan(sfxUiSelect, 0.5f);
            PlaySound(sfxUiSelect);
        } else {
            PlayUISFX("select.wav");
        }
    }
    void PlayUIConfirm() {
        if (IsSoundReady(sfxUiConfirm)) {
            SetSoundVolume(sfxUiConfirm, EffectiveVolume(0.85f, uiVolume));
            SetSoundPitch(sfxUiConfirm, 1.0f);
            SetSoundPan(sfxUiConfirm, 0.5f);
            PlaySound(sfxUiConfirm);
        } else {
            PlayUISFX("select.wav");
        }
    }
    void PlayUIBack() {
        if (IsSoundReady(sfxUiBack)) {
            SetSoundVolume(sfxUiBack, EffectiveVolume(0.80f, uiVolume));
            SetSoundPitch(sfxUiBack, 1.0f);
            SetSoundPan(sfxUiBack, 0.5f);
            PlaySound(sfxUiBack);
        }
    }
    void PlayUIToggle() {
        if (IsSoundReady(sfxUiToggle)) {
            SetSoundVolume(sfxUiToggle, EffectiveVolume(0.75f, uiVolume));
            SetSoundPitch(sfxUiToggle, 1.0f);
            SetSoundPan(sfxUiToggle, 0.5f);
            PlaySound(sfxUiToggle);
        }
    }
    void PlayUINotification() {
        if (IsSoundReady(sfxUiNotification)) {
            SetSoundVolume(sfxUiNotification, EffectiveVolume(0.85f, uiVolume));
            SetSoundPitch(sfxUiNotification, 1.0f);
            SetSoundPan(sfxUiNotification, 0.5f);
            PlaySound(sfxUiNotification);
        }
    }
    void PlayUIPause() {
        if (IsSoundReady(sfxUiPause)) {
            SetSoundVolume(sfxUiPause, EffectiveVolume(0.80f, uiVolume));
            SetSoundPitch(sfxUiPause, 1.0f);
            SetSoundPan(sfxUiPause, 0.5f);
            PlaySound(sfxUiPause);
        }
    }
    void PlayUIResume() {
        if (IsSoundReady(sfxUiResume)) {
            SetSoundVolume(sfxUiResume, EffectiveVolume(0.80f, uiVolume));
            SetSoundPitch(sfxUiResume, 1.0f);
            SetSoundPan(sfxUiResume, 0.5f);
            PlaySound(sfxUiResume);
        }
    }
    void PlayMissionStartStinger() {
        if (IsSoundReady(sfxStingerMissionStart)) {
            SetSoundVolume(sfxStingerMissionStart, EffectiveVolume(0.90f, musicVolume));
            SetSoundPitch(sfxStingerMissionStart, 1.0f);
            SetSoundPan(sfxStingerMissionStart, 0.5f);
            PlaySound(sfxStingerMissionStart);
        }
    }
    void PlayMissionWinStinger() {
        if (IsSoundReady(sfxStingerMissionWin)) {
            SetSoundVolume(sfxStingerMissionWin, EffectiveVolume(0.95f, musicVolume));
            SetSoundPitch(sfxStingerMissionWin, 1.0f);
            SetSoundPan(sfxStingerMissionWin, 0.5f);
            PlaySound(sfxStingerMissionWin);
        }
    }

    void PlayBreathSFX(Vec3 sourcePos, float intensity) {
        if (!IsSoundReady(sfxCharBreath)) return;
        float vol = clampf(0.22f + intensity * 0.4f, 0.22f, 0.7f);
        float pitch = clampf(0.95f + intensity * 0.15f, 0.9f, 1.1f);
        PlaySpatialSound(sfxCharBreath, sourcePos, vol, pitch);
    }

    void PlayWindRushSFX(Vec3 sourcePos, float strength) {
        if (!IsSoundReady(sfxWindRush)) return;
        float vol = clampf(0.18f + strength * 0.4f, 0.18f, 0.8f);
        float pitch = clampf(0.92f + strength * 0.16f, 0.85f, 1.2f);
        PlaySpatialSound(sfxWindRush, sourcePos, vol, pitch);
    }

    void PlaySprintAccelSFX(Vec3 sourcePos) {
        if (!IsSoundReady(sfxSprintAccel)) return;
        PlaySpatialSound(sfxSprintAccel, sourcePos, 0.7f, 0.95f + (rand() % 10) * 0.01f);
    }

    void PlayVaultSFX(Vec3 sourcePos) {
        if (!IsSoundReady(sfxVaultImpact)) return;
        PlaySpatialSound(sfxVaultImpact, sourcePos, 0.8f, 0.9f + (rand() % 20) * 0.01f);
    }

    void PlaySlideSFX(Vec3 sourcePos) {
        if (!IsSoundReady(sfxSlideLoop)) return;
        PlaySpatialSound(sfxSlideLoop, sourcePos, 0.65f, 0.95f + (rand() % 15) * 0.01f);
    }

    void PlayWallRunSFX(Vec3 sourcePos) {
        if (!IsSoundReady(sfxWallRun)) return;
        PlaySpatialSound(sfxWallRun, sourcePos, 0.6f, 0.95f + (rand() % 15) * 0.01f);
    }

    Sound LoadSoundSafe(const std::string& path) {
        if (!FileExists(path)) {
            LogStartup("[AudioManager] ✗ ERROR: Sound file not found: %s\n", path.c_str());
            return Sound{};
        }
        Sound sound = LoadSound(path.c_str());
        if (!IsSoundReady(sound)) {
            LogStartup("[AudioManager] ✗ ERROR: Failed to load sound: %s\n", path.c_str());
        }
        return sound;
    }

    Music LoadMusicSafe(const std::string& path, bool looping = true) {
        if (!FileExists(path)) {
            LogStartup("[AudioManager] ✗ ERROR: Music file not found: %s\n", path.c_str());
            return Music{};
        }
        Music music = LoadMusicStream(path.c_str());
        if (!IsMusicReady(music)) {
            LogStartup("[AudioManager] ✗ ERROR: Failed to load music: %s\n", path.c_str());
            return Music{};
        }
        music.looping = looping;
        return music;
    }

    void UnloadSoundSafe(Sound& sound) {
        if (IsSoundReady(sound)) {
            UnloadSound(sound);
            sound = Sound{};
        }
    }

    void UnloadMusicSafe(Music& music) {
        if (IsMusicReady(music)) {
            UnloadMusicStream(music);
            music = Music{};
        }
    }

    void SetMasterAudioVolume(float volume) {
        masterVolume = clampf(volume, 0.0f, 1.0f);
        if (audioDeviceReady) SetMasterVolume(audioMuted ? 0.0f : masterVolume);
    }

    void SetMute(bool mute) {
        audioMuted = mute;
        if (audioDeviceReady) SetMasterVolume(audioMuted ? 0.0f : masterVolume);
    }

    void SetMusicCategoryVolume(float volume) {
        musicVolume = clampf(volume, 0.0f, 1.0f);
    }

    void SetSFXCategoryVolume(float volume) {
        sfxVolume = clampf(volume, 0.0f, 1.0f);
    }

    void SetAmbientCategoryVolume(float volume) {
        ambientVolume = clampf(volume, 0.0f, 1.0f);
    }

    void SetUICategoryVolume(float volume) {
        uiVolume = clampf(volume, 0.0f, 1.0f);
    }

    void SetVoiceCategoryVolume(float volume) {
        voiceVolume = clampf(volume, 0.0f, 1.0f);
        auto activeVoice = soundCache.find(activeCharacterVoicePath);
        if (activeVoice != soundCache.end() && IsSoundReady(activeVoice->second) && IsSoundPlaying(activeVoice->second)) {
            SetSoundVolume(activeVoice->second, EffectiveVolume(0.95f, voiceVolume));
        }
    }

    void StartMusicStream(Music& music) {
        if (audioDeviceReady && IsMusicReady(music)) {
            PlayMusicStream(music);
        }
    }

    void StartAllMusicStreams() {
        StartMusicStream(mExploration);
        StartMusicStream(mTension);
        StartMusicStream(mCombat);
        StartMusicStream(mChase);
        // Dynamic Stems
        StartMusicStream(mStemAtmosphere);
        StartMusicStream(mStemPercussion);
        StartMusicStream(mStemBass);
        StartMusicStream(mStemMelody);
        StartMusicStream(mStemRhythm);
        StartMusicStream(mStemIntensity);
        // Ambience
        StartMusicStream(mUrban);
        StartMusicStream(mResidential);
        StartMusicStream(mIndustrial);
        StartMusicStream(mRural);
        StartMusicStream(mWater);
        StartMusicStream(mBirds);
        StartMusicStream(mRain);
        StartMusicStream(mWind);
        StartMusicStream(mCrickets);
        StartMusicStream(mPlayerEngine);
        for (int i = 0; i < 3; ++i) {
            StartMusicStream(mTrafficEngines[i]);
        }
        // AAA Motifs & Cinematic Bed
        StartMusicStream(mMotifNaya);
        StartMusicStream(mMotifSol);
        StartMusicStream(mMotifKite);
        StartMusicStream(mMotifDuet);
        StartMusicStream(mEmotionalTheme);
        StartMusicStream(mMenuTheme);
        StartMusicStream(mRooftopMachinery);
    }

    void Init() {
        CoInitialize(NULL);
        if (!audioDeviceReady) {
            InitAudioDevice();
            audioDeviceReady = IsAudioDeviceReady();
            if (audioDeviceReady) {
                AttachAudioMixedProcessor(CustomAudioMixedProcessor);
            }
        }

        if (!audioDeviceReady) {
            LogStartup("[AudioManager] ✗ ERROR: Audio device failed to initialize. Audio disabled.\n");
            return;
        }

        SetMasterAudioVolume(masterVolume);

        // Load Footstep sounds
        sfxFootConcrete = LoadSoundSafe("Sfx/footstep_concrete.wav");
        sfxFootGrass = LoadSoundSafe("Sfx/footstep_grass.wav");
        sfxFootDirt = LoadSoundSafe("Sfx/footstep_dirt.wav");
        sfxFootMetal = LoadSoundSafe("Sfx/footstep_metal.wav");
        sfxFootWood = LoadSoundSafe("Sfx/footstep_wood.wav");
        sfxFootWater = LoadSoundSafe("Sfx/footstep_water.wav");

        // Load AAA Multi-sample footstep banks
        for (int i = 0; i < 4; ++i) {
            char buf[64];
            sprintf(buf, "Sfx/footstep_concrete_%d.wav", i + 1);
            sfxFootConcreteVar[i] = LoadSoundSafe(buf);
            sprintf(buf, "Sfx/footstep_grass_%d.wav", i + 1);
            sfxFootGrassVar[i] = LoadSoundSafe(buf);
            sprintf(buf, "Sfx/footstep_dirt_%d.wav", i + 1);
            sfxFootDirtVar[i] = LoadSoundSafe(buf);
            sprintf(buf, "Sfx/footstep_metal_%d.wav", i + 1);
            sfxFootMetalVar[i] = LoadSoundSafe(buf);
            sprintf(buf, "Sfx/footstep_wood_%d.wav", i + 1);
            sfxFootWoodVar[i] = LoadSoundSafe(buf);
            sprintf(buf, "Sfx/footstep_water_%d.wav", i + 1);
            sfxFootWaterVar[i] = LoadSoundSafe(buf);
        }

        // Load player motion cues
        sfxCharJump = LoadSoundSafe("Sfx/char_jump.wav");
        sfxCharLand = LoadSoundSafe("Sfx/char_land.wav");
        sfxCharLandHard = LoadSoundSafe("Sfx/char_land_hard.wav");
        sfxCharBreath = LoadSoundSafe("Sfx/char_effort.wav");
        sfxWindRush = LoadSoundSafe("Sfx/wind_gust.wav");
        sfxSprintAccel = LoadSoundSafe("Sfx/sprint_accel.wav");
        sfxVaultImpact = LoadSoundSafe("Sfx/vault_impact.wav");
        sfxSlideLoop = LoadSoundSafe("Sfx/slide_loop.wav");
        sfxWallRun = LoadSoundSafe("Sfx/wall_run.wav");

        // Load AAA UI Sounds
        sfxUiSelect = LoadSoundSafe("Sfx/ui_select.wav");
        sfxUiConfirm = LoadSoundSafe("Sfx/ui_confirm.wav");
        sfxUiBack = LoadSoundSafe("Sfx/ui_back.wav");
        sfxUiToggle = LoadSoundSafe("Sfx/ui_toggle.wav");
        sfxUiNotification = LoadSoundSafe("Sfx/ui_notification.wav");
        sfxUiPause = LoadSoundSafe("Sfx/ui_pause.wav");
        sfxUiResume = LoadSoundSafe("Sfx/ui_resume.wav");

        // Load Transition Stingers & City Ambience
        sfxStingerMissionStart = LoadSoundSafe("Sfx/music_stinger_mission_start.wav");
        sfxStingerMissionWin = LoadSoundSafe("Sfx/music_stinger_mission_win.wav");
        sfxCitySiren = LoadSoundSafe("Sfx/sfx_city_siren.wav");
        sfxCityHorn = LoadSoundSafe("Sfx/sfx_city_horn.wav");

        // Load Music
        mExploration = LoadMusicSafe("Sfx/music_exploration.wav", true);
        mTension = LoadMusicSafe("Sfx/music_tension.wav", true);
        mCombat = LoadMusicSafe("Sfx/music_combat.wav", true);
        mChase = LoadMusicSafe("Sfx/music_chase.wav", true);
        mVictory = LoadMusicSafe("Sfx/music_victory.wav", false);
        mFailure = LoadMusicSafe("Sfx/music_failure.wav", false);

        // Load Dynamic Stems
        mStemAtmosphere = LoadMusicSafe("Sfx/stem_atmosphere.wav", true);
        mStemPercussion = LoadMusicSafe("Sfx/stem_percussion.wav", true);
        mStemBass = LoadMusicSafe("Sfx/stem_bass.wav", true);
        mStemMelody = LoadMusicSafe("Sfx/stem_melody.wav", true);
        mStemRhythm = LoadMusicSafe("Sfx/stem_rhythm.wav", true);
        mStemIntensity = LoadMusicSafe("Sfx/stem_intensity.wav", true);

        // Load AAA Motifs & Emotional Theme Bed
        mMotifNaya = LoadMusicSafe("Sfx/motif_naya.wav", true);
        mMotifSol = LoadMusicSafe("Sfx/motif_sol.wav", true);
        mMotifKite = LoadMusicSafe("Sfx/motif_kite.wav", true);
        mMotifDuet = LoadMusicSafe("Sfx/motif_duet.wav", true);
        mEmotionalTheme = LoadMusicSafe("Sfx/music_emotional.wav", true);
        mMenuTheme = LoadMusicSafe("AudioPack/Music/menu_theme.wav", true);
        if (IsMusicReady(mMenuTheme)) {
            SetMusicVolume(mMenuTheme, 0.0f);
            LogStartup("[AudioManager] ✓ Lobby theme loaded: AudioPack/Music/menu_theme.wav\n");
        }
        mRooftopMachinery = LoadMusicSafe("Sfx/ambient_machinery.wav", true);

        // Load Ambience
        mUrban = LoadMusicSafe("Sfx/ambient_urban.wav", true);
        mResidential = LoadMusicSafe("Sfx/ambient_residential.wav", true);
        mIndustrial = LoadMusicSafe("Sfx/ambient_industrial.wav", true);
        mRural = LoadMusicSafe("Sfx/ambient_rural.wav", true);
        mWater = LoadMusicSafe("Sfx/ambient_water.wav", true);
        mBirds = LoadMusicSafe("Sfx/morning_birds.wav", true);

        // Load Weather & Day/Night
        mRain = LoadMusicSafe("Sfx/rain_loop.wav", true);
        mWind = LoadMusicSafe("Sfx/wind_gust.wav", true);
        mCrickets = LoadMusicSafe("Sfx/evening_crickets.wav", true);

        // Load Player default engine (sedan)
        mPlayerEngine = LoadMusicSafe("Sfx/engine_sedan_loop.wav", true);
        playerEngineType = 2;

        // Load non-looping pop, hip-hop, and R&B tracks into the shared playlist.
        playlistCount = 0;
        const char* musicTracks[] = {
            "Sfx/pop_neon_pulse.wav",
            "Sfx/pop_midnight_drive.wav",
            "Sfx/pop_electric_hearts.wav",
            "Sfx/pop_skyline_groove.wav",
            "Sfx/pop_crystal_rain.wav",
            "Sfx/pop_velocity.wav",
            "AudioPack/Music/music_hiphop_lofi.ogg",
            "AudioPack/Music/music_hiphop_instrumental.mp3",
            "AudioPack/Music/music_rnb_way_it_is.mp3",
        };
        int numMusicTracks = sizeof(musicTracks) / sizeof(musicTracks[0]);
        for (int i = 0; i < numMusicTracks && playlistCount < MAX_PLAYLIST_TRACKS; i++) {
            Music m = LoadMusicSafe(musicTracks[i], false); // one-shot tracks advance only when they end
            if (IsMusicReady(m)) {
                playlist[playlistCount++] = m;
                LogStartup("[AudioManager] ✓ Playlist track loaded: %s\n", musicTracks[i]);
            } else {
                LogStartup("[AudioManager] ✗ WARNING: Failed to load playlist track: %s\n", musicTracks[i]);
            }
        }
        // Also try to load the existing exploration track as a fallback
        if (playlistCount == 0) {
            Music fallback = LoadMusicSafe("Sfx/music_exploration.wav", true);
            if (IsMusicReady(fallback)) {
                playlist[playlistCount++] = fallback;
                LogStartup("[AudioManager] ✓ Fallback music loaded: music_exploration.wav\n");
            }
        }
        // Start playing the first track
        if (playlistCount > 0) {
            playlistCurrent = 0;
            playlistPlaying = false;
            LogStartup("[AudioManager] ✓ Music playlist ready (%d tracks); playback waits for a gameplay state\n", playlistCount);
        } else {
            LogStartup("[AudioManager] ✗ WARNING: No playlist tracks loaded\n");
        }

        // Start all music/ambient streams
        StartAllMusicStreams();

        // Set initial volume state
        if (IsMusicReady(mExploration)) SetMusicVolume(mExploration, 0.0f);
        if (IsMusicReady(mTension)) SetMusicVolume(mTension, 0.0f);
        if (IsMusicReady(mCombat)) SetMusicVolume(mCombat, 0.0f);
        if (IsMusicReady(mChase)) SetMusicVolume(mChase, 0.0f);
        if (IsMusicReady(mUrban)) SetMusicVolume(mUrban, 0.0f);
        if (IsMusicReady(mResidential)) SetMusicVolume(mResidential, 0.0f);
        if (IsMusicReady(mIndustrial)) SetMusicVolume(mIndustrial, 0.0f);
        if (IsMusicReady(mRural)) SetMusicVolume(mRural, 0.0f);
        if (IsMusicReady(mWater)) SetMusicVolume(mWater, 0.0f);
        if (IsMusicReady(mBirds)) SetMusicVolume(mBirds, 0.0f);
        if (IsMusicReady(mRain)) SetMusicVolume(mRain, 0.0f);
        if (IsMusicReady(mWind)) SetMusicVolume(mWind, 0.0f);
        if (IsMusicReady(mCrickets)) SetMusicVolume(mCrickets, 0.0f);
        if (IsMusicReady(mPlayerEngine)) SetMusicVolume(mPlayerEngine, 0.0f);
        if (IsMusicReady(mMotifNaya)) SetMusicVolume(mMotifNaya, 0.0f);
        if (IsMusicReady(mMotifSol)) SetMusicVolume(mMotifSol, 0.0f);
        if (IsMusicReady(mMotifKite)) SetMusicVolume(mMotifKite, 0.0f);
        if (IsMusicReady(mMotifDuet)) SetMusicVolume(mMotifDuet, 0.0f);
        if (IsMusicReady(mEmotionalTheme)) SetMusicVolume(mEmotionalTheme, 0.0f);
        if (IsMusicReady(mRooftopMachinery)) SetMusicVolume(mRooftopMachinery, 0.0f);
        for (int i = 0; i < 3; ++i) {
            if (IsMusicReady(mTrafficEngines[i])) SetMusicVolume(mTrafficEngines[i], 0.0f);
            trafficEngineActive[i] = false;
            trafficEngineVehId[i] = -1;
            trafficEngineIsPolice[i] = false;
            trafficEngineVolume[i] = 0.0f;
        }
    }

    static std::string CharacterVoicePath(const std::string& text) {
        std::string safeName;
        safeName.reserve(text.size());
        for (unsigned char c : text) {
            if (c >= 'A' && c <= 'Z') {
                safeName.push_back((char)(c - 'A' + 'a'));
            } else if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
                safeName.push_back((char)c);
            } else if (!safeName.empty() && safeName.back() != '_') {
                safeName.push_back('_');
            }
        }
        while (!safeName.empty() && safeName.back() == '_') safeName.pop_back();
        return safeName.empty() ? std::string() : std::string("Sfx/") + safeName + ".wav";
    }

    void StopCharacterVoice() {
        if (!activeCharacterVoicePath.empty()) {
            auto previous = soundCache.find(activeCharacterVoicePath);
            if (previous != soundCache.end() && IsSoundReady(previous->second) && IsSoundPlaying(previous->second)) {
                StopSound(previous->second);
            }
            activeCharacterVoicePath.clear();
        }
        activeCharacterVoiceLineId.clear();
        dialogueCooldown = 0.0f;
    }

    float PlayDialogueAsset(const std::string& lineId, const std::string& speaker,
                            const std::string& text, const std::string& path) {
        StopCharacterVoice();
        if (lineId.empty() || text.empty() || path.empty() || !FileExists(path)) return 0.0f;

        Sound& sound = GetCachedSound(path);
        if (!IsSoundReady(sound) || sound.frameCount <= 0 || sound.stream.sampleRate <= 0) return 0.0f;
        const float voiceGain = EffectiveVolume(0.95f, voiceVolume);
        SetSoundVolume(sound, voiceGain);
        SetSoundPitch(sound, 1.0f);
        SetSoundPan(sound, 0.5f);
        PlaySound(sound);
        activeCharacterVoicePath = NormalizeAudioPath(path);
        activeCharacterVoiceLineId = lineId;

        const float duration = (float)sound.frameCount / (float)sound.stream.sampleRate;
        if (voiceGain > 0.0f) {
            voiceDuckTimer = std::max(voiceDuckTimer, clampf(duration + 0.20f, 0.35f, 12.0f));
        }
        dialogueCooldown = std::max(dialogueCooldown, duration + 0.55f);
        return duration;
    }

    std::string ValidateDialogueAsset(const std::string& path) {
        if (path.empty() || !FileExists(path)) return "MISSING_ASSET";
        if (!audioDeviceReady) return "AUDIO_DEVICE_UNAVAILABLE";
        Sound sound = LoadSound(path.c_str());
        const bool valid = IsSoundReady(sound) && sound.frameCount > 0 && sound.stream.sampleRate > 0;
        if (IsSoundReady(sound)) UnloadSound(sound);
        return valid ? "LOAD_OK" : "LOAD_FAILED";
    }

    static std::string DialogueSlug(const std::string& text) {
        std::string slug;
        for (unsigned char c : text) {
            if (c >= 'A' && c <= 'Z') slug.push_back((char)(c - 'A' + 'a'));
            else if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) slug.push_back((char)c);
            else if (!slug.empty() && slug.back() != '_') slug.push_back('_');
        }
        while (!slug.empty() && slug.back() == '_') slug.pop_back();
        return slug;
    }

    float PlayCharacterVoiceLine(bool isNaya, const std::string& text,
                                 const std::string& lineId = "", const std::string& audioPath = "") {
        const std::string speaker = isNaya ? "Naya" : "Sol";
        const std::string resolvedId = lineId.empty()
            ? "direct_" + DialogueSlug(speaker) + "_" + DialogueSlug(text) : lineId;
        const std::string resolvedPath = audioPath.empty()
            ? "Sfx/StoryVoices/" + resolvedId + ".wav" : audioPath;
        return PlayDialogueAsset(resolvedId, speaker, text, resolvedPath);
    }

    void CharacterSpeak(bool isNaya, const std::string& text,
                        const std::string& lineId = "", const std::string& audioPath = "") {
        const float voiceDuration = PlayCharacterVoiceLine(isNaya, text, lineId, audioPath);
        if (voiceDuration > 0.0f) {
            triggerChemistryDialogue((isNaya ? "Naya: " : "Sol: ") + text,
                                     isNaya ? RGB(255, 100, 200) : RGB(100, 255, 255),
                                     voiceDuration + 0.15f);
        }
        dialogueCooldown = 8.0f;
    }
    
    DialogueOption PickWeighted(const std::vector<DialogueOption>& options) {
        int total = 0;
        for (const auto& o : options) total += o.weight;
        if (total <= 0) return DialogueOption{};
        int r = rand() % total;
        int cur = 0;
        for (const auto& o : options) {
            cur += o.weight;
            if (r < cur) return o;
        }
        return options.empty() ? DialogueOption{} : options[0];
    }

    static std::string ContextName(int contextType) {
        if (contextType == 1) return "low_stamina";
        if (contextType == 2) return "high_flow";
        if (contextType == 3) return "swap";
        return "praise";
    }

    static DialogueOption MakeContextOption(bool isNaya, int contextType, int index,
                                            const std::string& text, int weight) {
        char number[8]; sprintf(number, "%02d", index + 1);
        const std::string lineId = std::string("context_") + (isNaya ? "naya_" : "sol_") +
                                   ContextName(contextType) + "_" + number;
        return DialogueOption{text, weight, lineId, "Sfx/StoryVoices/" + lineId + ".wav"};
    }

    std::vector<DialogueOption> ContextualDialoguePool(bool isNaya, int contextType) {
        std::vector<DialogueOption> pool;
        if (contextType == 1) {
            if (isNaya) pool = { MakeContextOption(true, 1, 0, "I'm fine. Just give me one breath.", 10), MakeContextOption(true, 1, 1, "If I slow down, don't make it a whole thing.", 8), MakeContextOption(true, 1, 2, "Okay. One breath, then I race you.", 5) };
            else pool = { MakeContextOption(false, 1, 0, "I need a breath. You don't have to turn around.", 10), MakeContextOption(false, 1, 1, "My legs vote for a closer roof.", 8), MakeContextOption(false, 1, 2, "I'm okay. Checking that you're okay too.", 5) };
        } else if (contextType == 2) {
            if (isNaya) pool = { MakeContextOption(true, 2, 0, "Keep up, Sol. That one was clean.", 10), MakeContextOption(true, 2, 1, "That landing? We should frame it.", 10), MakeContextOption(true, 2, 2, "I had it. Mostly. You saw nothing.", 5) };
            else pool = { MakeContextOption(false, 2, 0, "You made that look easy. Annoying.", 10), MakeContextOption(false, 2, 1, "We found the rhythm again.", 10), MakeContextOption(false, 2, 2, "That shortcut was yours. I'll allow it.", 5) };
        } else if (contextType == 3) {
            if (isNaya) pool = { MakeContextOption(true, 3, 0, "Tag me in. You're making that look easy.", 10), MakeContextOption(true, 3, 1, "My turn. Try not to miss me.", 10), MakeContextOption(true, 3, 2, "Lead's mine. Stay in my shadow.", 5) };
            else pool = { MakeContextOption(false, 3, 0, "I'll take point. And yes, I checked the landing.", 10), MakeContextOption(false, 3, 1, "My turn. You can worry from behind.", 10), MakeContextOption(false, 3, 2, "Lead swap. No hovering, Naya.", 5) };
        } else {
            if (isNaya) pool = { MakeContextOption(true, 0, 0, "That catch was clean. I knew you'd land it.", 10), MakeContextOption(true, 0, 1, "Nice footwork, Sol. Don't look surprised.", 10), MakeContextOption(true, 0, 2, "You were right about that shortcut.", 5) };
            else pool = { MakeContextOption(false, 0, 0, "That was a lovely landing, big sis.", 10), MakeContextOption(false, 0, 1, "I saw you hesitate, then nail it.", 10), MakeContextOption(false, 0, 2, "Good call, Naya. I won't gloat.", 5) };
        }
        return pool;
    }

    void RegisterContextualDialogueAssets() {
        for (int contextType = 0; contextType < 4; ++contextType) {
            for (int speaker = 0; speaker < 2; ++speaker) {
                const bool isNaya = speaker == 0;
                const std::vector<DialogueOption> pool = ContextualDialoguePool(isNaya, contextType);
                for (const DialogueOption& line : pool) {
                    registerDialogueAsset(line.lineId, isNaya ? "Naya" : "Sol", line.text, line.audioPath);
                }
            }
        }
        const std::string directId = "direct_naya_max_sync_neon_overlink";
        registerDialogueAsset(directId, "Naya", "MAX SYNC: NEON OVERLINK!", "Sfx/StoryVoices/" + directId + ".wav");
    }
    
    void CharacterSpeakContextual(Runner& r, int contextType) {
        if (dialogueCooldown > 0.0f) return;
        
        const bool isNaya = (r.name == "Naya");
        if (contextType == 1) PlayActionSFX("char_pain.wav");
        else if (contextType == 2) PlayActionSFX("char_effort.wav");
        const DialogueOption selected = PickWeighted(ContextualDialoguePool(isNaya, contextType));
        if (!selected.text.empty()) CharacterSpeak(isNaya, selected.text, selected.lineId, selected.audioPath);
    }
    
    void PlayActionSFX(const std::string& soundFile) {
        Sound& sound = GetCachedSound(soundFile);
        if (!IsSoundReady(sound)) return;

        std::string normalized = NormalizeAudioPath(soundFile);
        if (normalized.rfind("Sfx/char_", 0) == 0 || normalized.find("police_chatter") != std::string::npos) {
            voiceDuckTimer = std::max(voiceDuckTimer, 0.35f);
        }

        SetSoundVolume(sound, EffectiveVolume(0.95f, sfxVolume));
        // Spatial playback mutates these properties; reset them for one-shot UI/action sounds.
        SetSoundPitch(sound, 1.0f);
        SetSoundPan(sound, 0.5f);
        PlaySound(sound);
    }

    void PlayUISFX(const std::string& soundFile) {
        Sound& sound = GetCachedSound(soundFile);
        if (!IsSoundReady(sound)) return;
        SetSoundVolume(sound, EffectiveVolume(0.85f, uiVolume));
        SetSoundPitch(sound, 1.0f);
        SetSoundPan(sound, 0.5f);
        PlaySound(sound);
    }

    void PlaySpatialSFX(const std::string& soundFile, Vec3 sourcePos, float baseVol = 1.0f, float pitch = 1.0f) {
        Sound& sound = GetCachedSound(soundFile);
        if (!IsSoundReady(sound)) return;

        float dx = sourcePos.x - gCamPos.x;
        float dy = sourcePos.y - gCamPos.y;
        float dz = sourcePos.z - gCamPos.z;
        float dist = sqrtf(dx*dx + dy*dy + dz*dz);

        if (dist > 150.0f) return; // Distance culling

        float vol = EffectiveVolume(baseVol / (1.0f + 0.05f * dist), sfxVolume);
        float pan = 0.5f + 0.5f * (dx / (dist + 0.01f));

        SetSoundVolume(sound, vol);
        SetSoundPitch(sound, pitch);
        SetSoundPan(sound, clampf(pan, 0.0f, 1.0f));
        PlaySound(sound);
    }
    
    static inline float EqualPowerCurve(float v) {
        return std::sin(clampf(v, 0.0f, 1.0f) * (PI * 0.5f));
    }

    void updateAdaptiveAudio(float dt) {
        updateAudioDucking(dt);

        // 1. Determine target adaptive audio state
        if (gGame.phase == Phase::Paused) {
            targetAudioState = AudioState::Pause;
        } else if (gGame.phase == Phase::Won) {
            targetAudioState = AudioState::MissionComplete;
        } else if (storyCinematicActive() || gGame.storyChoiceActive) {
            targetAudioState = AudioState::EmotionalCinematic;
        } else if (gGame.phase == Phase::Ready || gGame.phase == Phase::LevelSelect || 
                   gGame.phase == Phase::CharacterSelect || gGame.phase == Phase::Customization || 
                   gGame.phase == Phase::SkillTree || gGame.phase == Phase::CarShop || 
                   gGame.phase == Phase::WeaponShop || gGame.phase == Phase::AudioSettings) {
            targetAudioState = AudioState::Menu;
        } else if (gGame.phase == Phase::Running) {
            Runner& lead = gGame.lead == 0 ? gGame.naya : gGame.sol;
            bool highCombat = false;
            for (const auto& drone : gDrones) {
                if (drone.isFiring || drone.isFiringSecondary) {
                    highCombat = true;
                    break;
                }
            }
            if (gGame.wantedLevel >= 3 || (gGame.wantedLevel >= 2 && highCombat) || gGame.sync >= 92.0f) {
                targetAudioState = AudioState::HighIntensity;
            } else if (gGame.wantedLevel >= 1 || lead.isFiringWeapon || highCombat) {
                targetAudioState = AudioState::Action;
            } else if (gGame.mission.active || isStoryMission(gGame.currentSeason, gGame.currentLevel)) {
                targetAudioState = AudioState::Mission;
            } else if (gGame.gtaMode || gGame.openWorldMode) {
                targetAudioState = AudioState::OpenWorld;
            } else {
                targetAudioState = AudioState::Exploration;
            }
        } else {
            targetAudioState = AudioState::Menu;
        }

        // 2. Handle state transition events & stingers
        if (targetAudioState != currentAudioState) {
            if (targetAudioState == AudioState::MissionComplete) {
                PlayMissionWinStinger();
            } else if (targetAudioState == AudioState::Mission && 
                      (currentAudioState == AudioState::Exploration || currentAudioState == AudioState::OpenWorld)) {
                PlayMissionStartStinger();
            } else if (targetAudioState == AudioState::Pause) {
                PlayUIPause();
            } else if (currentAudioState == AudioState::Pause && targetAudioState == AudioState::Exploration) {
                PlayUIResume();
            }
            currentAudioState = targetAudioState;
        }

        // 3. Calculate target volumes for music layers and motifs
        float targetExploration = 0.0f;
        float targetTension = 0.0f;
        float targetCombat = 0.0f;
        float targetChase = 0.0f;
        float targetEmotional = 0.0f;

        float targetAtmosphere = 0.4f;
        float targetPercussion = 0.0f;
        float targetBass = 0.0f;
        float targetMelody = 0.0f;
        float targetRhythm = 0.0f;
        float targetIntensity = 0.0f;

        float targetNayaMotif = 0.0f;
        float targetSolMotif = 0.0f;
        float targetKiteMotif = 0.0f;
        float targetDuetMotif = 0.0f;

        float targetPlaylist = 0.0f;
        float targetMenuTheme = 0.0f;

        switch (currentAudioState) {
            case AudioState::Menu:
                if (IsMusicReady(mMenuTheme)) {
                    targetMenuTheme = 1.0f;
                    targetAtmosphere = 0.18f;
                    targetMelody = 0.0f;
                } else {
                    // Preserve the existing menu bed if the optional theme is unavailable.
                    targetAtmosphere = 0.55f;
                    targetMelody = 0.25f;
                }
                break;

            case AudioState::OpenWorld:
                targetExploration = 0.70f;
                targetAtmosphere = 0.45f;
                targetRhythm = 0.35f;
                targetPlaylist = (gGame.inVehicle && gGame.radioTrackIndex != -1) ? 0.0f : 0.35f;
                break;

            case AudioState::Exploration:
                targetExploration = 1.0f;
                targetAtmosphere = 0.50f;
                targetRhythm = 0.30f;
                targetPlaylist = (gGame.inVehicle && gGame.radioTrackIndex != -1) ? 0.0f : 0.30f;
                break;

            case AudioState::Mission:
                targetExploration = 0.40f;
                targetTension = 0.60f;
                targetRhythm = 0.70f;
                targetPercussion = 0.45f;
                targetPlaylist = 0.15f;
                break;

            case AudioState::Action:
                targetCombat = 1.0f;
                targetTension = 0.40f;
                targetPercussion = 0.85f;
                targetBass = 0.75f;
                targetRhythm = 0.80f;
                targetIntensity = 0.50f;
                break;

            case AudioState::HighIntensity:
                targetChase = 1.0f;
                targetCombat = 0.50f;
                targetIntensity = 1.0f;
                targetPercussion = 1.0f;
                targetBass = 0.90f;
                targetRhythm = 0.95f;
                break;

            case AudioState::EmotionalCinematic:
                targetEmotional = 1.0f;
                targetAtmosphere = 0.60f;
                break;

            case AudioState::MissionComplete:
                targetExploration = 0.30f;
                targetMelody = 0.50f;
                break;

            case AudioState::Pause:
                targetAtmosphere = 0.40f;
                break;
        }

        // 4. Movement-driven stem & motif modulations during gameplay
        if (gGame.phase == Phase::Running) {
            Runner& lead = gGame.lead == 0 ? gGame.naya : gGame.sol;
            float speedMag = sqrtf(lead.velocity.x * lead.velocity.x + lead.velocity.z * lead.velocity.z);

            if (speedMag > 7.0f) targetRhythm = std::max(targetRhythm, 0.65f);
            if (speedMag > 17.0f || lead.dashTimer > 0.0f) {
                targetPercussion = std::max(targetPercussion, 0.90f);
                targetBass = std::max(targetBass, 0.80f);
            }
            if (lead.airTime > 0.20f || lead.isGrappling || lead.vaultTimer > 0.0f) {
                targetMelody = std::max(targetMelody, 0.85f);
            }
            if (lead.slideTimer > 0.0f || lead.hydroplaneTimer > 0.0f) {
                targetBass = std::max(targetBass, 0.90f);
            }

            // Character & Journey Motifs
            if (gGame.lead == 0 && speedMag > 6.0f) {
                targetNayaMotif = clampf(speedMag / 20.0f, 0.2f, 0.75f);
            } else if (gGame.lead == 1 && speedMag > 5.0f) {
                targetSolMotif = clampf(speedMag / 18.0f, 0.2f, 0.75f);
            }

            // Kite Motif (when following the kite closely)
            float kdx = lead.position.x - gKite.position.x;
            float kdy = lead.position.y - gKite.position.y;
            float kdz = lead.position.z - gKite.position.z;
            float kiteDist = std::sqrt(kdx * kdx + kdy * kdy + kdz * kdz);
            if (kiteDist < 40.0f) {
                targetKiteMotif = clampf((40.0f - kiteDist) / 40.0f, 0.0f, 0.60f);
            }

            // Duet Resonance Motif (active when synchronization is high)
            if (gGame.sync > 70.0f) {
                targetDuetMotif = clampf((gGame.sync - 70.0f) / 30.0f, 0.0f, 0.85f);
            }
        }

        float fadeSpeed = 1.6f * dt;
        volExploration = approach(volExploration, targetExploration, fadeSpeed);
        volTension = approach(volTension, targetTension, fadeSpeed);
        volCombat = approach(volCombat, targetCombat, fadeSpeed * 1.5f);
        volChase = approach(volChase, targetChase, fadeSpeed * 1.5f);
        volEmotionalTheme = approach(volEmotionalTheme, targetEmotional, fadeSpeed);

        volStemAtmosphere = approach(volStemAtmosphere, targetAtmosphere, fadeSpeed);
        volStemPercussion = approach(volStemPercussion, targetPercussion, fadeSpeed * 1.8f);
        volStemBass = approach(volStemBass, targetBass, fadeSpeed * 1.8f);
        volStemMelody = approach(volStemMelody, targetMelody, fadeSpeed * 1.5f);
        volStemRhythm = approach(volStemRhythm, targetRhythm, fadeSpeed * 1.8f);
        volStemIntensity = approach(volStemIntensity, targetIntensity, fadeSpeed * 2.2f);
        volMenu = approach(volMenu, targetMenuTheme, fadeSpeed);
        volPlaylist = approach(volPlaylist, targetPlaylist, fadeSpeed);

        volMotifNaya = approach(volMotifNaya, targetNayaMotif, fadeSpeed * 1.5f);
        volMotifSol = approach(volMotifSol, targetSolMotif, fadeSpeed * 1.5f);
        volMotifKite = approach(volMotifKite, targetKiteMotif, fadeSpeed * 1.2f);
        volMotifDuet = approach(volMotifDuet, targetDuetMotif, fadeSpeed * 1.5f);

        float urgency = clampf((gGame.sync - 50.0f) * 0.02f, 0.0f, 0.40f);
        SetMusicVolume(mExploration, MusicVolume(EqualPowerCurve(volExploration) * 0.38f * (1.0f - urgency * 0.25f)));
        SetMusicVolume(mTension, MusicVolume((EqualPowerCurve(volTension) + urgency * 0.15f) * 0.38f));
        SetMusicVolume(mCombat, MusicVolume(EqualPowerCurve(volCombat) * 0.42f));
        SetMusicVolume(mChase, MusicVolume(EqualPowerCurve(volChase) * 0.42f));
        SetMusicVolume(mEmotionalTheme, MusicVolume(EqualPowerCurve(volEmotionalTheme) * 0.48f));

        SetMusicVolume(mStemAtmosphere, MusicVolume(EqualPowerCurve(volStemAtmosphere) * 0.38f));
        SetMusicVolume(mStemPercussion, MusicVolume(EqualPowerCurve(volStemPercussion) * 0.35f));
        SetMusicVolume(mStemBass, MusicVolume(EqualPowerCurve(volStemBass) * 0.30f));
        SetMusicVolume(mStemMelody, MusicVolume(EqualPowerCurve(volStemMelody) * 0.38f));
        SetMusicVolume(mStemRhythm, MusicVolume(EqualPowerCurve(volStemRhythm) * 0.32f));
        SetMusicVolume(mStemIntensity, MusicVolume(EqualPowerCurve(volStemIntensity) * 0.42f));
        SetMusicVolume(mMenuTheme, MusicVolume(EqualPowerCurve(volMenu) * 0.32f));

        SetMusicVolume(mMotifNaya, MusicVolume(EqualPowerCurve(volMotifNaya) * 0.38f));
        SetMusicVolume(mMotifSol, MusicVolume(EqualPowerCurve(volMotifSol) * 0.38f));
        SetMusicVolume(mMotifKite, MusicVolume(EqualPowerCurve(volMotifKite) * 0.34f));
        SetMusicVolume(mMotifDuet, MusicVolume(EqualPowerCurve(volMotifDuet) * 0.44f));

        // Start, pause, and crossfade the complete-track playlist with gameplay states.
        if (playlistCount > 0) {
            if (targetPlaylist > 0.001f && !playlistPlaying) {
                PlayMusicStream(playlist[playlistCurrent]);
                playlistPlaying = true;
            }
            if (playlistPlaying) {
                SetMusicVolume(playlist[playlistCurrent], MusicVolume(volPlaylist));
                if (targetPlaylist <= 0.001f && volPlaylist <= 0.001f) {
                    PauseMusicStream(playlist[playlistCurrent]);
                    playlistPlaying = false;
                }
            }
        }
    }

    void updateDynamicMusic(float dt) {
        updateAdaptiveAudio(dt);
    }
    
    void updateAmbientZones(float dt, Vec3 listenerPos) {
        int desiredZone = 0; // Urban

        if (gGame.gtaMode) {
            // Check zone based on coordinates
            if (listenerPos.x < -100.0f || listenerPos.x > 500.0f) {
                desiredZone = 3; // Rural
            } else if (150.0f <= listenerPos.x && listenerPos.x < 300.0f) {
                desiredZone = 1; // Residential
            } else if (300.0f <= listenerPos.x && listenerPos.x <= 500.0f) {
                desiredZone = 2; // Industrial
            }
        } else {
            // Water zone during high weather intensity on Season 2 (Pinnacle/Water theme)
            if (gGame.currentSeason == 1 && gGame.weatherIntensity > 0.4f) {
                desiredZone = 4; // Water
            }
        }

        float fadeSpeed = 0.8f * dt;
        volUrban = approach(volUrban, (desiredZone == 0) ? 1.0f : 0.0f, fadeSpeed);
        volResidential = approach(volResidential, (desiredZone == 1) ? 1.0f : 0.0f, fadeSpeed);
        volIndustrial = approach(volIndustrial, (desiredZone == 2) ? 1.0f : 0.0f, fadeSpeed);
        volRural = approach(volRural, (desiredZone == 3) ? 1.0f : 0.0f, fadeSpeed);
        volWater = approach(volWater, (desiredZone == 4) ? 1.0f : 0.0f, fadeSpeed);

        // Rooftop machinery hum (active when elevated on rooftops)
        float targetMachinery = (listenerPos.y > 14.0f) ? 0.35f : 0.0f;
        volRooftopMachinery = approach(volRooftopMachinery, targetMachinery, fadeSpeed);
        SetMusicVolume(mRooftopMachinery, AmbientVolume(volRooftopMachinery * 0.30f));

        // Living City random ambience events (distant sirens, horns)
        if (gGame.phase == Phase::Running && (gGame.gtaMode || desiredZone <= 1)) {
            cityAmbienceCooldown -= dt;
            if (cityAmbienceCooldown <= 0.0f) {
                cityAmbienceCooldown = 16.0f + (float)(rand() % 24);
                if (rand() % 2 == 0) {
                    if (IsSoundReady(sfxCitySiren)) {
                        float pan = (rand() % 100) / 100.0f;
                        SetSoundPan(sfxCitySiren, pan);
                        SetSoundVolume(sfxCitySiren, EffectiveVolume(0.35f, ambientVolume));
                        PlaySound(sfxCitySiren);
                    }
                } else {
                    if (IsSoundReady(sfxCityHorn)) {
                        float pan = (rand() % 100) / 100.0f;
                        SetSoundPan(sfxCityHorn, pan);
                        SetSoundVolume(sfxCityHorn, EffectiveVolume(0.30f, ambientVolume));
                        PlaySound(sfxCityHorn);
                    }
                }
            }
        }

        float birdTarget = 0.0f;
        if (!gGame.gtaMode) {
            birdTarget = 0.45f;
        } else {
            birdTarget = (desiredZone == 1 || desiredZone == 3 || desiredZone == 4) ? 0.45f : 0.0f;
        }
        if (gGame.currentSeason == 1) birdTarget *= 0.45f;
        if (gGame.weatherIntensity > 0.5f) birdTarget *= 0.4f;
        volBirds = approach(volBirds, birdTarget, fadeSpeed);

        SetMusicVolume(mUrban, AmbientVolume(volUrban * 0.25f));
        SetMusicVolume(mResidential, AmbientVolume(volResidential * 0.25f));
        SetMusicVolume(mIndustrial, AmbientVolume(volIndustrial * 0.25f));
        SetMusicVolume(mRural, AmbientVolume(volRural * 0.25f));
        SetMusicVolume(mWater, AmbientVolume(volWater * 0.3f));
        SetMusicVolume(mBirds, AmbientVolume(volBirds * 0.28f));
    }
    
    void updateWeatherAndDayNight(float dt, float dayFactor) {
        // Rain volume
        float targetRainVol = (gGame.currentSeason == 1) ? gGame.weatherIntensity : 0.0f;
        volRain = approach(volRain, targetRainVol, 0.5f * dt);
        SetMusicVolume(mRain, AmbientVolume(volRain * 0.45f));

        // Wind volume
        float windVolume = 0.15f + (gGame.windSpeed / 15.0f) * 0.45f;
        SetMusicVolume(mWind, AmbientVolume(windVolume));
        float windPitch = 0.75f + (gGame.windSpeed / 15.0f) * 0.55f;
        SetMusicPitch(mWind, windPitch);

        // Crickets (night ambient)
        float targetCrickets = (dayFactor < 0.35f) ? 1.0f : 0.0f;
        volCrickets = approach(volCrickets, targetCrickets, 0.4f * dt);
        SetMusicVolume(mCrickets, AmbientVolume(volCrickets * 0.22f));
    }
    
    void updatePlayerEngine(float dt, bool inVehicle, float speed, int carType) {
        if (!inVehicle) {
            if (audioDeviceReady && IsMusicReady(mPlayerEngine)) {
                SetMusicVolume(mPlayerEngine, 0.0f);
            }
            playerEngineType = -1;
            return;
        }

        if (carType != playerEngineType) {
            UnloadMusicSafe(mPlayerEngine);
            if (carType == 1) {
                mPlayerEngine = LoadMusicSafe("Sfx/engine_sports_loop.wav", true);
            } else if (carType == 2) {
                mPlayerEngine = LoadMusicSafe("Sfx/engine_truck_loop.wav", true);
            } else {
                mPlayerEngine = LoadMusicSafe("Sfx/engine_sedan_loop.wav", true);
            }
            mPlayerEngine.looping = true;
            StartMusicStream(mPlayerEngine);
            playerEngineType = carType;
        }

        float rpmFactor = clampf(std::fabs(speed) / 50.0f, 0.0f, 1.0f);
        float pitch = 0.85f + rpmFactor * 1.0f;
        SetMusicPitch(mPlayerEngine, pitch);
        SetMusicVolume(mPlayerEngine, AmbientVolume(0.45f + rpmFactor * 0.15f));
    }    
    void updateTrafficEngineSounds(float dt) {
        if (!gGame.gtaMode) {
            for(int i = 0; i < 3; i++) {
                trafficEngineVolume[i] = approach(trafficEngineVolume[i], 0.0f, 2.0f * dt);
                SetMusicVolume(mTrafficEngines[i], AmbientVolume(trafficEngineVolume[i]));
                trafficEngineActive[i] = false;
                trafficEngineVehId[i] = -1;
            }
            return;
        }

        struct DistVeh {
            int id;
            bool isPolice;
            Vec3 pos;
            float dist;
            float speed;
            float heading;
        };
        std::vector<DistVeh> list;

        for (size_t i = 0; i < gTrafficCars.size(); i++) {
            if (gGame.inVehicle && (int)i == gGame.vehicleIndex) continue;
            float dx = gTrafficCars[i].position.x - gCamPos.x;
            float dy = gTrafficCars[i].position.y - gCamPos.y;
            float dz = gTrafficCars[i].position.z - gCamPos.z;
            float d = sqrtf(dx*dx + dy*dy + dz*dz);
            list.push_back({(int)i, false, gTrafficCars[i].position, d, gTrafficCars[i].speed, gTrafficCars[i].heading});
        }
        for (size_t i = 0; i < gPoliceVehicles.size(); i++) {
            float dx = gPoliceVehicles[i].position.x - gCamPos.x;
            float dy = gPoliceVehicles[i].position.y - gCamPos.y;
            float dz = gPoliceVehicles[i].position.z - gCamPos.z;
            float d = sqrtf(dx*dx + dy*dy + dz*dz);
            list.push_back({(int)i, true, gPoliceVehicles[i].position, d, gPoliceVehicles[i].speed, gPoliceVehicles[i].heading});
        }

        std::sort(list.begin(), list.end(), [](const DistVeh& a, const DistVeh& b) {
            return a.dist < b.dist;
        });

        for (int ch = 0; ch < 3; ch++) {
            if (ch >= (int)list.size() || list[ch].dist > 110.0f) {
                trafficEngineVolume[ch] = approach(trafficEngineVolume[ch], 0.0f, 2.0f * dt);
                SetMusicVolume(mTrafficEngines[ch], AmbientVolume(trafficEngineVolume[ch]));
                trafficEngineActive[ch] = false;
                trafficEngineVehId[ch] = -1;
                continue;
            }

            const auto& veh = list[ch];
            if (!trafficEngineActive[ch] && IsMusicReady(mTrafficEngines[ch])) {
                StartMusicStream(mTrafficEngines[ch]);
            }

            float vol = 0.35f / (1.0f + 0.05f * veh.dist);
            trafficEngineVolume[ch] = vol;

            float pan = 0.5f + 0.5f * ((veh.pos.x - gCamPos.x) / (veh.dist + 0.01f));

            float listenerVelX = 0.0f;
            if (gGame.inVehicle && gGame.vehicleIndex >= 0 && gGame.vehicleIndex < (int)gStreetVehicles.size()) {
                listenerVelX = cosf(gStreetVehicles[gGame.vehicleIndex].heading) * gStreetVehicles[gGame.vehicleIndex].speed;
            } else {
                listenerVelX = (gGame.lead == 0 ? gGame.naya.velocity.x : gGame.sol.velocity.x);
            }
            float sourceVelX = cosf(veh.heading) * veh.speed;
            float relVelX = sourceVelX - listenerVelX;
            float doppler = 1.0f - (relVelX / 340.0f);

            float rpm = 0.85f + (veh.speed / 45.0f) * 0.7f;
            
            SetMusicVolume(mTrafficEngines[ch], AmbientVolume(trafficEngineVolume[ch]));
            SetMusicPitch(mTrafficEngines[ch], clampf(rpm * doppler, 0.4f, 2.2f));

            trafficEngineActive[ch] = true;
            trafficEngineVehId[ch] = veh.id;
            trafficEngineIsPolice[ch] = veh.isPolice;
        }
    }
    
    void updateAllStreams(float dt) {
        if (!audioDeviceReady) return;
        updateAudioDucking(dt);

        if (IsMusicReady(mExploration)) UpdateMusicStream(mExploration);
        if (IsMusicReady(mTension)) UpdateMusicStream(mTension);
        if (IsMusicReady(mCombat)) UpdateMusicStream(mCombat);
        if (IsMusicReady(mChase)) UpdateMusicStream(mChase);
        if (IsMusicReady(mUrban)) UpdateMusicStream(mUrban);
        if (IsMusicReady(mResidential)) UpdateMusicStream(mResidential);
        if (IsMusicReady(mIndustrial)) UpdateMusicStream(mIndustrial);
        if (IsMusicReady(mRural)) UpdateMusicStream(mRural);
        if (IsMusicReady(mWater)) UpdateMusicStream(mWater);
        if (IsMusicReady(mRain)) UpdateMusicStream(mRain);
        if (IsMusicReady(mWind)) UpdateMusicStream(mWind);
        if (IsMusicReady(mCrickets)) UpdateMusicStream(mCrickets);
        if (IsMusicReady(mPlayerEngine)) UpdateMusicStream(mPlayerEngine);

        // Dynamic Stems
        if (IsMusicReady(mStemAtmosphere)) UpdateMusicStream(mStemAtmosphere);
        if (IsMusicReady(mStemPercussion)) UpdateMusicStream(mStemPercussion);
        if (IsMusicReady(mStemBass)) UpdateMusicStream(mStemBass);
        if (IsMusicReady(mStemMelody)) UpdateMusicStream(mStemMelody);
        if (IsMusicReady(mStemRhythm)) UpdateMusicStream(mStemRhythm);
        if (IsMusicReady(mStemIntensity)) UpdateMusicStream(mStemIntensity);

        // Motifs & Cinematic Bed
        if (IsMusicReady(mMotifNaya)) UpdateMusicStream(mMotifNaya);
        if (IsMusicReady(mMotifSol)) UpdateMusicStream(mMotifSol);
        if (IsMusicReady(mMotifKite)) UpdateMusicStream(mMotifKite);
        if (IsMusicReady(mMotifDuet)) UpdateMusicStream(mMotifDuet);
        if (IsMusicReady(mEmotionalTheme)) UpdateMusicStream(mEmotionalTheme);
        if (IsMusicReady(mMenuTheme)) UpdateMusicStream(mMenuTheme);
        if (IsMusicReady(mRooftopMachinery)) UpdateMusicStream(mRooftopMachinery);

        // Advance the single active playlist stream only when it ends or is skipped.
        if (playlistCount > 0 && playlistPlaying) {
            int cur = playlistCurrent;
            if (IsMusicReady(playlist[cur])) {
                UpdateMusicStream(playlist[cur]);
                // Check if track finished or skip requested
                bool trackEnded = !IsMusicStreamPlaying(playlist[cur]);
                if (trackEnded || playlistSkipRequested) {
                    // Stop current track
                    StopMusicStream(playlist[cur]);
                    // Advance to next track
                    playlistCurrent = (playlistCurrent + 1) % playlistCount;
                    // Start next track
                    PlayMusicStream(playlist[playlistCurrent]);
                    SetMusicVolume(playlist[playlistCurrent], MusicVolume(volPlaylist));
                    playlistSkipRequested = false;
                }
            }
        }
        if (IsMusicReady(mVictory)) UpdateMusicStream(mVictory);
        if (IsMusicReady(mFailure)) UpdateMusicStream(mFailure);
        for (int i = 0; i < 3; ++i) {
            if (IsMusicReady(mTrafficEngines[i])) UpdateMusicStream(mTrafficEngines[i]);
        }
    }

    void UpdateRecognition() {}

    void Shutdown() {
        if (audioDeviceReady) {
            UnloadSoundSafe(sfxFootConcrete);
            UnloadSoundSafe(sfxFootGrass);
            UnloadSoundSafe(sfxFootDirt);
            UnloadSoundSafe(sfxFootMetal);
            UnloadSoundSafe(sfxFootWood);
            UnloadSoundSafe(sfxFootWater);

            for (int i = 0; i < 4; ++i) {
                UnloadSoundSafe(sfxFootConcreteVar[i]);
                UnloadSoundSafe(sfxFootGrassVar[i]);
                UnloadSoundSafe(sfxFootDirtVar[i]);
                UnloadSoundSafe(sfxFootMetalVar[i]);
                UnloadSoundSafe(sfxFootWoodVar[i]);
                UnloadSoundSafe(sfxFootWaterVar[i]);
            }

            UnloadSoundSafe(sfxCharJump);
            UnloadSoundSafe(sfxCharLand);
            UnloadSoundSafe(sfxCharLandHard);
            UnloadSoundSafe(sfxCharBreath);
            UnloadSoundSafe(sfxWindRush);
            UnloadSoundSafe(sfxSprintAccel);
            UnloadSoundSafe(sfxVaultImpact);
            UnloadSoundSafe(sfxSlideLoop);
            UnloadSoundSafe(sfxWallRun);

            UnloadSoundSafe(sfxUiSelect);
            UnloadSoundSafe(sfxUiConfirm);
            UnloadSoundSafe(sfxUiBack);
            UnloadSoundSafe(sfxUiToggle);
            UnloadSoundSafe(sfxUiNotification);
            UnloadSoundSafe(sfxUiPause);
            UnloadSoundSafe(sfxUiResume);

            UnloadSoundSafe(sfxStingerMissionStart);
            UnloadSoundSafe(sfxStingerMissionWin);
            UnloadSoundSafe(sfxCitySiren);
            UnloadSoundSafe(sfxCityHorn);

            UnloadMusicSafe(mExploration);
            UnloadMusicSafe(mTension);
            UnloadMusicSafe(mCombat);
            UnloadMusicSafe(mChase);
            UnloadMusicSafe(mVictory);
            UnloadMusicSafe(mFailure);

            UnloadMusicSafe(mStemAtmosphere);
            UnloadMusicSafe(mStemPercussion);
            UnloadMusicSafe(mStemBass);
            UnloadMusicSafe(mStemMelody);
            UnloadMusicSafe(mStemRhythm);
            UnloadMusicSafe(mStemIntensity);

            UnloadMusicSafe(mMotifNaya);
            UnloadMusicSafe(mMotifSol);
            UnloadMusicSafe(mMotifKite);
            UnloadMusicSafe(mMotifDuet);
            UnloadMusicSafe(mEmotionalTheme);
            UnloadMusicSafe(mMenuTheme);
            UnloadMusicSafe(mRooftopMachinery);

            UnloadMusicSafe(mUrban);
            UnloadMusicSafe(mResidential);
            UnloadMusicSafe(mIndustrial);
            UnloadMusicSafe(mRural);
            UnloadMusicSafe(mWater);
            UnloadMusicSafe(mBirds);

            UnloadMusicSafe(mRain);
            UnloadMusicSafe(mWind);
            UnloadMusicSafe(mCrickets);
            UnloadMusicSafe(mPlayerEngine);

            for (int i = 0; i < playlistCount; i++) {
                UnloadMusicSafe(playlist[i]);
            }
            playlistPlaying = false;
            playlistCount = 0;

            for(int i = 0; i < 3; i++) {
                UnloadMusicSafe(mTrafficEngines[i]);
            }

            for (auto& pair : soundCache) {
                UnloadSoundSafe(pair.second);
            }
            soundCache.clear();

            CloseAudioDevice();
            audioDeviceReady = false;
        } else {
            for (auto& pair : soundCache) {
                UnloadSoundSafe(pair.second);
            }
            soundCache.clear();
        }
        CoUninitialize();
    }
};

using VoiceSystem = AudioManager;
static VoiceSystem gVoice;

// ============================================================================
