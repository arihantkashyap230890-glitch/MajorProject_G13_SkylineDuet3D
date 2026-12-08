#include "VoiceSystem.h"

void VoiceSystem::SetDialogueSink(DialogueSink sink) {
    dialogueSink = sink;
}

void VoiceSystem::Init() {
    CoInitialize(NULL);
    InitAudioDevice();
    sfxFootstep = LoadSound("footstep.wav");
    mWind = LoadMusicStream("wind.wav");
    if (IsMusicReady(mWind)){
        mWind.looping = true;
        PlayMusicStream(mWind);
    }
}

void VoiceSystem::CharacterSpeak(bool isNaya, const std::string& text) {
    if (dialogueSink) {
        dialogueSink((isNaya ? "Naya: " : "Sol: ") + text,
                     isNaya ? RGB(255, 100, 200) : RGB(100, 255, 255));
    }
    dialogueCooldown = 8.0f;
    
    std::string safeName = "";
    for (char c : text) {
        if (isalnum((unsigned char)c)) safeName += tolower((unsigned char)c);
        else if (!safeName.empty() && safeName.back() != '_') safeName += '_';
    }
    while(!safeName.empty() && safeName.back() == '_') safeName.pop_back();
    safeName += ".wav";
    
    PlayActionSFX(safeName);
}

std::string VoiceSystem::PickWeighted(const std::vector<DialogueOption>& options) {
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

void VoiceSystem::CharacterSpeakContextual(Runner& r, int contextType) {
    if (dialogueCooldown > 0.0f && contextType != 3) return;

    bool isNaya = (r.name == "Naya");
    std::vector<DialogueOption> pool;

    if (contextType == 1) {
        if (isNaya) pool = { {"*Huff* Legs... heavy...", 10}, {"Energy failing, speed remaining!", 8}, {"Override... physical limits!", 5} };
        else pool = { {"Precision requires... more oxygen...", 10}, {"Efficiency dropping... need a breather.", 8}, {"Calculating... remaining endurance.", 5} };
    } else if (contextType == 2) {
        if (isNaya) pool = { {"I'm the wind, Sol! Catch me!", 10}, {"This rhythm! It's perfect!", 10}, {"Nothing can stop us now!", 5} };
        else pool = { {"Synchronization at peak resonance.", 10}, {"Total clarity. Witness the line.", 10}, {"Optimal traversal patterns detected.", 5} };
    } else if (contextType == 3) {
        if (isNaya) pool = { {"Tagging in! Watch the slipstream!", 10}, {"My turn to burn! I'm taking lead!", 10}, {"Switching! Try to keep up!", 5} };
        else pool = { {"Transitioning to lead. Line calculated.", 10}, {"I've got the point. Stay close.", 10}, {"Lead position secured.", 5} };
    } else {
        if (isNaya) pool = { {"Sick landing, Sol!", 10}, {"We're breaking records today!", 10}, {"Neon pulse, duet hearts!", 5} };
        else pool = { {"Perfect execution, Naya.", 10}, {"Harmonic move. Proceed.", 10}, {"Optimal alignment.", 5} };
    }

    CharacterSpeak(isNaya, PickWeighted(pool));
    if (contextType == 3) dialogueCooldown = 1.5f;
}

void VoiceSystem::PlayActionSFX(const std::string& soundFile) {
    if (soundCache.find(soundFile) == soundCache.end()) {
        soundCache[soundFile] = LoadSound(soundFile.c_str());
    }
    if (soundCache[soundFile].stream.buffer != NULL) {
        PlaySound(soundCache[soundFile]);
    } else {
        PlaySoundA(soundFile.c_str(), NULL, SND_FILENAME | SND_ASYNC | SND_NOSTOP);
    }
}

void VoiceSystem::UpdateRecognition() {}

void VoiceSystem::Shutdown() {
    for (auto& pair : soundCache) {
        UnloadSound(pair.second);
    }
    soundCache.clear();
    UnloadSound(sfxFootstep);
    UnloadMusicStream(mWind);
    CloseAudioDevice();
    CoUninitialize();
}
