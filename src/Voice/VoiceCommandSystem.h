#pragma once

#include <atomic>
#include <deque>
#include <map>
#include <mutex>
#include <string>
#include <thread>

namespace skyline {
namespace voice {

enum class VoiceCommand {
    None,
    StartGame,
    EnterSkillLab,
    SelectMission,
    StartInspection,
    ConfirmInspection,
    MoveLeft,
    MoveRight,
    MoveForward,
    MoveBackward,
    Center,
    Jump,
    JumpForward,
    JumpBackward,
    JumpLeft,
    JumpRight,
    RunJumpForward,
    RunJumpLeft,
    RunJumpRight,
    BackwardJump,
    Slide,
    Sprint,
    Dash,
    Climb,
    Stop,
    Pause,
    Resume,
    Restart,
    RepeatInstructions,
    Hint,
    ExplainTask,
    ShowProgress
};

class VoiceCommandSystem {
public:
    VoiceCommandSystem();
    ~VoiceCommandSystem();
    VoiceCommandSystem(const VoiceCommandSystem&) = delete;
    VoiceCommandSystem& operator=(const VoiceCommandSystem&) = delete;

    bool Start(const std::string& grammarPath);
    void Stop();
    void SetEnabled(bool enabled);
    void SetGameplayMode(bool active, bool paused);
    void ClearPendingCommands();
    void Speak(const std::string& text);
    bool IsEnabled() const;
    bool IsListening() const;
    bool IsAvailable() const;
    bool PopCommand(VoiceCommand& command);
    unsigned long RecognitionSequence() const;
    std::string Status() const;
    std::string LastRecognized() const;

private:
    struct QueuedCommand {
        VoiceCommand command;
        unsigned long queuedAtMs;
    };

    void WorkerMain(std::string grammarPath);
    void SetStatus(const std::string& status);
    void PublishRecognized(const std::wstring& phrase, float confidence);

    std::atomic<bool> stopRequested_;
    std::atomic<bool> enabled_;
    std::atomic<bool> gameplayActive_;
    std::atomic<bool> pausedControl_;
    std::atomic<bool> listening_;
    std::atomic<bool> available_;
    std::atomic<bool> workerRunning_;
    std::atomic<unsigned long> recognitionSequence_;
    std::thread worker_;
    mutable std::mutex dataMutex_;
    std::mutex queueMutex_;
    std::deque<QueuedCommand> commands_;
    std::deque<std::string> speechRequests_;
    std::string status_;
    std::string lastRecognized_;
    std::map<std::wstring, VoiceCommand> commandAliases_;
    VoiceCommand lastPublishedCommand_;
    unsigned long lastPublishedAtMs_;
};

const char* CommandName(VoiceCommand command);

} // namespace voice
} // namespace skyline
