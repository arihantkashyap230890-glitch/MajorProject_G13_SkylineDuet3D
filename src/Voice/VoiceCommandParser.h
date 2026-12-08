#pragma once

#include "voice/VoiceCommandSystem.h"

#include <algorithm>
#include <cwctype>
#include <string>

namespace skyline {
namespace voice {

inline std::wstring NormalizeCommandPhrase(std::wstring value) {
    std::transform(value.begin(), value.end(), value.begin(),
                   [](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });
    while (!value.empty() && std::iswspace(value.front())) value.erase(value.begin());
    while (!value.empty() && std::iswspace(value.back())) value.pop_back();
    return value;
}

inline VoiceCommand ParseVoiceCommand(const std::wstring& raw) {
    const std::wstring phrase = NormalizeCommandPhrase(raw);
    if (phrase == L"jump left" || phrase == L"move left and jump" ||
        phrase == L"go left and jump" || phrase == L"left then jump" ||
        phrase == L"go left then jump" || phrase == L"move left then jump") return VoiceCommand::JumpLeft;
    if (phrase == L"jump right" || phrase == L"move right and jump" ||
        phrase == L"go right and jump" || phrase == L"right then jump" ||
        phrase == L"go right then jump" || phrase == L"move right then jump") return VoiceCommand::JumpRight;
    if (phrase == L"jump forward" || phrase == L"forward jump") return VoiceCommand::JumpForward;
    if (phrase == L"jump backward" || phrase == L"backward jump") return VoiceCommand::JumpBackward;
    if (phrase == L"rump" || phrase == L"vault") return VoiceCommand::RunJumpForward;
    if (phrase == L"leftvault") return VoiceCommand::RunJumpLeft;
    if (phrase == L"rightvault") return VoiceCommand::RunJumpRight;
    if (phrase == L"back vault" || phrase == L"backvault") return VoiceCommand::BackwardJump;
    if (phrase == L"left" || phrase == L"go left" || phrase == L"move left") return VoiceCommand::MoveLeft;
    if (phrase == L"right" || phrase == L"go right" || phrase == L"move right") return VoiceCommand::MoveRight;
    if (phrase == L"forward" || phrase == L"go forward" || phrase == L"move forward") return VoiceCommand::MoveForward;
    if (phrase == L"backward" || phrase == L"go backward" || phrase == L"move backward") return VoiceCommand::MoveBackward;
    if (phrase == L"center" || phrase == L"centre") return VoiceCommand::Center;
    if (phrase == L"jump" || phrase == L"leap") return VoiceCommand::Jump;
    if (phrase == L"slide") return VoiceCommand::Slide;
    if (phrase == L"run" || phrase == L"sprint") return VoiceCommand::Sprint;
    if (phrase == L"dash") return VoiceCommand::Dash;
    if (phrase == L"climb") return VoiceCommand::Climb;
    if (phrase == L"stop" || phrase == L"halt") return VoiceCommand::Stop;
    if (phrase == L"pause") return VoiceCommand::Pause;
    if (phrase == L"resume") return VoiceCommand::Resume;
    return VoiceCommand::None;
}

inline VoiceCommand ParseVoiceCommandTarget(const std::wstring& raw) {
    const std::wstring target = NormalizeCommandPhrase(raw);
    if (target == L"run_jump_forward") return VoiceCommand::RunJumpForward;
    if (target == L"run_jump_left") return VoiceCommand::RunJumpLeft;
    if (target == L"run_jump_right") return VoiceCommand::RunJumpRight;
    if (target == L"backward_jump") return VoiceCommand::BackwardJump;
    if (target == L"jump_forward") return VoiceCommand::JumpForward;
    if (target == L"jump_backward") return VoiceCommand::JumpBackward;
    if (target == L"move_left") return VoiceCommand::MoveLeft;
    if (target == L"move_right") return VoiceCommand::MoveRight;
    if (target == L"move_forward") return VoiceCommand::MoveForward;
    if (target == L"move_backward") return VoiceCommand::MoveBackward;
    if (target == L"center") return VoiceCommand::Center;
    if (target == L"jump") return VoiceCommand::Jump;
    if (target == L"slide") return VoiceCommand::Slide;
    if (target == L"sprint" || target == L"run") return VoiceCommand::Sprint;
    if (target == L"dash") return VoiceCommand::Dash;
    if (target == L"climb") return VoiceCommand::Climb;
    if (target == L"stop" || target == L"halt") return VoiceCommand::Stop;
    if (target == L"pause") return VoiceCommand::Pause;
    if (target == L"resume") return VoiceCommand::Resume;
    return ParseVoiceCommand(target);
}

} // namespace voice
} // namespace skyline
