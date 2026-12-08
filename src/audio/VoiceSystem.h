#pragma once

#include "../game/GameTypes.h"
#include <map>
#include <string>
#include <functional>
struct VoiceSystem {
    using DialogueSink = std::function<void(const std::string&, COLORREF)>;

    float dialogueCooldown = 0.0f;
    Sound sfxFootstep{};
    Music mWind{};
    std::map<std::string, Sound> soundCache;
    DialogueSink dialogueSink;

    void SetDialogueSink(DialogueSink sink);
    void Init();
    void CharacterSpeak(bool isNaya, const std::string& text);
    std::string PickWeighted(const std::vector<DialogueOption>& options);
    void CharacterSpeakContextual(Runner& r, int contextType);
    void PlayActionSFX(const std::string& soundFile);
    void UpdateRecognition();
    void Shutdown();
};
