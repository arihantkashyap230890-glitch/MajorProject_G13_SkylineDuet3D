#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <sapi.h>

#include "voice/VoiceCommandSystem.h"
#include "voice/VoiceCommandParser.h"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <sstream>
#include <vector>

namespace skyline {
namespace voice {
namespace {

static const unsigned long COMMAND_EXPIRY_MS = 900UL;

std::wstring toWide(const std::string& value) {
    if (value.empty()) return std::wstring();
    const int count = MultiByteToWideChar(CP_UTF8, 0, value.c_str(), -1, nullptr, 0);
    if (count <= 1) return std::wstring();
    std::wstring output(static_cast<size_t>(count), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, value.c_str(), -1, &output[0], count);
    output.resize(static_cast<size_t>(count - 1));
    return output;
}

std::string toUtf8(const std::wstring& value) {
    if (value.empty()) return std::string();
    const int count = WideCharToMultiByte(CP_UTF8, 0, value.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (count <= 1) return std::string();
    std::string output(static_cast<size_t>(count), '\0');
    WideCharToMultiByte(CP_UTF8, 0, value.c_str(), -1, &output[0], count, nullptr, nullptr);
    output.resize(static_cast<size_t>(count - 1));
    return output;
}

struct ConfiguredAlias {
    std::wstring phrase;
    VoiceCommand command;
};

bool isConfigurablePhrase(const std::wstring& phrase) {
    if (phrase.empty()) return false;
    for (std::wstring::const_iterator it = phrase.begin(); it != phrase.end(); ++it) {
        const wchar_t c = *it;
        const bool allowed = (c >= L'a' && c <= L'z') || (c >= L'0' && c <= L'9') ||
            c == L' ' || c == L'-' || c == L'\'';
        if (!allowed) return false;
    }
    return true;
}

void loadCommandAliases(const std::string& grammarPath,
                        std::map<std::wstring, VoiceCommand>& aliases,
                        std::vector<ConfiguredAlias>& configured) {
    const size_t extension = grammarPath.find_last_of('.');
    const std::string aliasPath = (extension == std::string::npos
        ? grammarPath : grammarPath.substr(0, extension)) + ".aliases";
    std::ifstream file(aliasPath.c_str(), std::ios::in | std::ios::binary);
    std::string line;
    while (std::getline(file, line)) {
        if (line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xef &&
            static_cast<unsigned char>(line[1]) == 0xbb && static_cast<unsigned char>(line[2]) == 0xbf) {
            line.erase(0, 3);
        }
        const size_t comment = line.find('#');
        if (comment != std::string::npos) line.erase(comment);
        const size_t separator = line.find('=');
        if (separator == std::string::npos) continue;
        const std::wstring phrase = NormalizeCommandPhrase(toWide(line.substr(0, separator)));
        const VoiceCommand command = ParseVoiceCommandTarget(toWide(line.substr(separator + 1)));
        // Keep built-in commands authoritative. The sidecar is for adding user aliases.
        if (command == VoiceCommand::None || ParseVoiceCommand(phrase) != VoiceCommand::None ||
            !isConfigurablePhrase(phrase)) continue;
        if (aliases.insert(std::make_pair(phrase, command)).second) {
            configured.push_back(ConfiguredAlias{ phrase, command });
        }
    }
}

std::string escapeXmlText(const std::string& value) {
    std::string escaped;
    escaped.reserve(value.size());
    for (std::string::const_iterator it = value.begin(); it != value.end(); ++it) {
        if (*it == '&') escaped += "&amp;";
        else if (*it == '<') escaped += "&lt;";
        else if (*it == '>') escaped += "&gt;";
        else escaped += *it;
    }
    return escaped;
}

bool prepareRuntimeGrammar(const std::string& grammarPath,
                          const std::vector<ConfiguredAlias>& aliases,
                          std::wstring& runtimeGrammarPath,
                          bool& generated) {
    runtimeGrammarPath = toWide(grammarPath);
    generated = false;
    if (aliases.empty()) return true;

    std::ifstream grammarFile(grammarPath.c_str(), std::ios::in | std::ios::binary);
    if (!grammarFile) return false;
    const std::string grammar((std::istreambuf_iterator<char>(grammarFile)),
                              std::istreambuf_iterator<char>());
    const size_t gameplay = grammar.find("<rule id=\"gameplay\"");
    const size_t insertionPoint = gameplay == std::string::npos
        ? std::string::npos : grammar.find("</one-of>", gameplay);
    if (insertionPoint == std::string::npos) return false;

    std::string additions;
    for (std::vector<ConfiguredAlias>::const_iterator it = aliases.begin(); it != aliases.end(); ++it) {
        additions += "      <item>" + escapeXmlText(toUtf8(it->phrase)) + "</item>\n";
    }
    std::string runtimeGrammar = grammar;
    runtimeGrammar.insert(insertionPoint, additions);

    WCHAR tempDirectory[MAX_PATH] = {};
    WCHAR tempFile[MAX_PATH] = {};
    const DWORD directoryLength = GetTempPathW(MAX_PATH, tempDirectory);
    if (directoryLength == 0 || directoryLength >= MAX_PATH ||
        GetTempFileNameW(tempDirectory, L"sdv", 0, tempFile) == 0) return false;
    HANDLE output = CreateFileW(tempFile, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                                FILE_ATTRIBUTE_TEMPORARY, nullptr);
    if (output == INVALID_HANDLE_VALUE) {
        DeleteFileW(tempFile);
        return false;
    }
    DWORD written = 0;
    const DWORD byteCount = static_cast<DWORD>(runtimeGrammar.size());
    const BOOL writeOk = WriteFile(output, runtimeGrammar.data(), byteCount, &written, nullptr);
    CloseHandle(output);
    if (!writeOk || written != byteCount) {
        DeleteFileW(tempFile);
        return false;
    }
    runtimeGrammarPath = tempFile;
    generated = true;
    return true;
}

void setErrorStatus(std::mutex& mutex, std::string& status, const char* stage, HRESULT hr) {
    const char* reason = "SAPI/Windows audio error";
    if (static_cast<unsigned long>(hr) == 0x80045001UL) reason = "SPERR_UNINITIALIZED: speech input is not initialized";
    else if (static_cast<unsigned long>(hr) == 0x80045003UL) reason = "SPERR_UNSUPPORTED_FORMAT: the microphone format is unsupported or busy";
    if (static_cast<unsigned long>(hr) == 0x80045054UL) reason = "SPERR_NOT_TOPLEVEL_RULE: SAPI grammar rule is not public";
    else if (static_cast<unsigned long>(hr) == 0x80045006UL) reason = "SPERR_DEVICE_BUSY: microphone is busy";
    else if (static_cast<unsigned long>(hr) == 0x80045008UL) reason = "SPERR_DEVICE_NOT_ENABLED: microphone is disabled";
    else if (static_cast<unsigned long>(hr) == 0x80045009UL) reason = "SPERR_NO_DRIVER: no microphone driver is installed";
    else if (static_cast<unsigned long>(hr) == 0x80045078UL) reason = "SPERR_AUDIO_NOT_FOUND: no microphone input is available";
    else if (static_cast<unsigned long>(hr) == 0x80004005UL) reason = "E_FAIL: SAPI reported an unspecified audio/recognizer failure";
    char message[192];
    sprintf_s(message, "ERROR: %s: %s (0x%08lx)", stage, reason, static_cast<unsigned long>(hr));
    std::lock_guard<std::mutex> lock(mutex);
    status = message;
}

HRESULT getDefaultAudioInputToken(ISpObjectToken** token) {
    if (!token) return E_POINTER;
    *token = nullptr;

    ISpObjectTokenCategory* category = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_SpObjectTokenCategory, nullptr, CLSCTX_ALL,
                                  IID_ISpObjectTokenCategory, reinterpret_cast<void**>(&category));
    if (SUCCEEDED(hr)) hr = category->SetId(SPCAT_AUDIOIN, FALSE);

    WCHAR* tokenId = nullptr;
    if (SUCCEEDED(hr)) hr = category->GetDefaultTokenId(&tokenId);
    if (SUCCEEDED(hr) && !tokenId) hr = E_FAIL;
    if (SUCCEEDED(hr)) {
        hr = CoCreateInstance(CLSID_SpObjectToken, nullptr, CLSCTX_ALL,
                              IID_ISpObjectToken, reinterpret_cast<void**>(token));
    }
    if (SUCCEEDED(hr)) hr = (*token)->SetId(SPCAT_AUDIOIN, tokenId, FALSE);

    if (tokenId) CoTaskMemFree(tokenId);
    if (category) category->Release();
    if (FAILED(hr) && *token) {
        (*token)->Release();
        *token = nullptr;
    }
    return hr;
}

struct WorkerRunGuard {
    std::atomic<bool>& running;
    ~WorkerRunGuard() { running.store(false); }
};

} // namespace

VoiceCommandSystem::VoiceCommandSystem()
    : stopRequested_(false), enabled_(true), gameplayActive_(false), pausedControl_(false),
      listening_(false), available_(false), workerRunning_(false), recognitionSequence_(0),
      status_("Voice starting"),
      lastRecognized_(), lastPublishedCommand_(VoiceCommand::None), lastPublishedAtMs_(0) {}

VoiceCommandSystem::~VoiceCommandSystem() { Stop(); }

bool VoiceCommandSystem::Start(const std::string& grammarPath) {
    if (workerRunning_.load()) return true;
    if (worker_.joinable()) worker_.join();
    stopRequested_.store(false);
    workerRunning_.store(true);
    try {
        worker_ = std::thread(&VoiceCommandSystem::WorkerMain, this, grammarPath);
        return true;
    } catch (...) {
        workerRunning_.store(false);
        SetStatus("ERROR: could not start offline speech worker");
        return false;
    }
}

void VoiceCommandSystem::Stop() {
    stopRequested_.store(true);
    gameplayActive_.store(false);
    pausedControl_.store(false);
    if (worker_.joinable()) worker_.join();
    listening_.store(false);
    available_.store(false);
    ClearPendingCommands();
}

void VoiceCommandSystem::SetEnabled(bool enabled) {
    enabled_.store(enabled);
    if (!enabled) {
        gameplayActive_.store(false);
        pausedControl_.store(false);
        std::lock_guard<std::mutex> lock(queueMutex_);
        commands_.clear();
    }
}

void VoiceCommandSystem::SetGameplayMode(bool active, bool paused) {
    const bool pausedControl = !active && paused;
    const bool gameplayChanged = gameplayActive_.exchange(active) != active;
    const bool pauseChanged = pausedControl_.exchange(pausedControl) != pausedControl;
    if (gameplayChanged || pauseChanged) ClearPendingCommands();
}

void VoiceCommandSystem::ClearPendingCommands() {
    std::lock_guard<std::mutex> lock(queueMutex_);
    commands_.clear();
}

void VoiceCommandSystem::Speak(const std::string& text) {
    if (text.empty()) return;
    std::lock_guard<std::mutex> lock(queueMutex_);
    if (speechRequests_.size() >= 8) speechRequests_.pop_front();
    speechRequests_.push_back(text);
}

bool VoiceCommandSystem::IsEnabled() const { return enabled_.load(); }
bool VoiceCommandSystem::IsListening() const { return listening_.load(); }
bool VoiceCommandSystem::IsAvailable() const { return available_.load(); }
unsigned long VoiceCommandSystem::RecognitionSequence() const { return recognitionSequence_.load(); }

bool VoiceCommandSystem::PopCommand(VoiceCommand& command) {
    std::lock_guard<std::mutex> lock(queueMutex_);
    const unsigned long now = GetTickCount();
    while (!commands_.empty()) {
        const QueuedCommand queued = commands_.front();
        commands_.pop_front();
        if (now - queued.queuedAtMs > COMMAND_EXPIRY_MS) continue;
        command = queued.command;
        return true;
    }
    return false;
}

std::string VoiceCommandSystem::Status() const {
    std::lock_guard<std::mutex> lock(dataMutex_);
    return status_;
}

std::string VoiceCommandSystem::LastRecognized() const {
    std::lock_guard<std::mutex> lock(dataMutex_);
    return lastRecognized_;
}

void VoiceCommandSystem::SetStatus(const std::string& status) {
    std::lock_guard<std::mutex> lock(dataMutex_);
    status_ = status;
}

void VoiceCommandSystem::PublishRecognized(const std::wstring& phrase, float confidence) {
    VoiceCommand command = ParseVoiceCommand(phrase);
    if (command == VoiceCommand::None) {
        const std::wstring normalized = NormalizeCommandPhrase(phrase);
        std::map<std::wstring, VoiceCommand>::const_iterator alias = commandAliases_.find(normalized);
        if (alias != commandAliases_.end()) command = alias->second;
    }
    const std::string recognized = toUtf8(phrase);
    const bool gameplayActive = gameplayActive_.load();
    const bool pausedControl = pausedControl_.load();
    const bool modeAllowsCommand = gameplayActive ||
        (pausedControl && command == VoiceCommand::Resume);
    {
        std::lock_guard<std::mutex> lock(dataMutex_);
        lastRecognized_ = recognized;
        if (confidence < 0.50f) {
            std::ostringstream message;
            message << "Low confidence: " << recognized << " (confidence="
                    << std::fixed << std::setprecision(2) << confidence << ")";
            status_ = message.str();
        }
        else if (command == VoiceCommand::None) status_ = "Ignored: unsupported speech";
        else if (pausedControl && command != VoiceCommand::Resume) status_ = "Paused; say Resume";
        else if (!modeAllowsCommand) status_ = "Voice commands are only active during gameplay";
        else {
            std::ostringstream message;
            message << "Recognized: " << recognized << " -> " << CommandName(command)
                    << " (confidence=" << std::fixed << std::setprecision(2) << confidence << ")";
            status_ = message.str();
        }
    }
    recognitionSequence_.fetch_add(1);
    if (confidence < 0.50f || command == VoiceCommand::None ||
        !modeAllowsCommand) return;

    const unsigned long now = GetTickCount();
    if (command == lastPublishedCommand_ && now - lastPublishedAtMs_ < 350UL) return;
    lastPublishedCommand_ = command;
    lastPublishedAtMs_ = now;
    std::lock_guard<std::mutex> lock(queueMutex_);
    if (commands_.size() >= 16) commands_.pop_front();
    commands_.push_back(QueuedCommand{ command, now });
}

void VoiceCommandSystem::WorkerMain(std::string grammarPath) {
    WorkerRunGuard runGuard{workerRunning_};
    const HRESULT initHr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (FAILED(initHr)) {
        setErrorStatus(dataMutex_, status_, "COM initialization", initHr);
        return;
    }

    commandAliases_.clear();
    std::vector<ConfiguredAlias> configuredAliases;
    loadCommandAliases(grammarPath, commandAliases_, configuredAliases);
    std::wstring wideGrammarPath;
    bool generatedGrammar = false;
    if (!prepareRuntimeGrammar(grammarPath, configuredAliases, wideGrammarPath, generatedGrammar)) {
        SetStatus("ERROR: could not prepare the configured voice command grammar");
        CoUninitialize();
        return;
    }

    ISpRecoContext* context = nullptr;
    ISpRecognizer* recognizer = nullptr;
    ISpRecoGrammar* grammar = nullptr;
    ISpVoice* speaker = nullptr;
    ISpObjectToken* microphoneToken = nullptr;
    const char* setupStage = "In-process recognizer creation";
    HRESULT hr = CoCreateInstance(CLSID_SpInprocRecognizer, nullptr, CLSCTX_ALL,
                                  IID_ISpRecognizer, reinterpret_cast<void**>(&recognizer));
    if (SUCCEEDED(hr)) {
        setupStage = "Default microphone selection";
        hr = getDefaultAudioInputToken(&microphoneToken);
    }
    if (SUCCEEDED(hr)) {
        setupStage = "Microphone input configuration";
        hr = recognizer->SetInput(microphoneToken, TRUE);
    }
    if (SUCCEEDED(hr)) {
        setupStage = "Recognition context creation";
        hr = recognizer->CreateRecoContext(&context);
    }
    if (SUCCEEDED(hr)) {
        setupStage = "Recognition event setup";
        hr = context->SetNotifyWin32Event();
    }
    const ULONGLONG interest = SPFEI(SPEI_RECOGNITION) | SPFEI(SPEI_FALSE_RECOGNITION) |
                               SPFEI(SPEI_INTERFERENCE) | SPFEI(SPEI_SOUND_START) |
                               SPFEI(SPEI_END_SR_STREAM);
    if (SUCCEEDED(hr)) {
        setupStage = "Recognition event interests";
        hr = context->SetInterest(interest, interest);
    }
    if (SUCCEEDED(hr)) {
        setupStage = "Command grammar creation";
        hr = context->CreateGrammar(1, &grammar);
    }
    if (SUCCEEDED(hr)) {
        setupStage = "Command grammar load";
        hr = grammar->LoadCmdFromFile(wideGrammarPath.c_str(), SPLO_DYNAMIC);
    }
    // Keep the public root enabled. Disabling it makes activated child rules
    // unreachable in the Windows SAPI command grammar.
    if (SUCCEEDED(hr)) {
        setupStage = "Command grammar activation";
        hr = grammar->SetRuleState(L"command", nullptr, SPRS_ACTIVE);
    }
    if (SUCCEEDED(hr)) hr = grammar->SetRuleState(L"gameplay", nullptr, SPRS_INACTIVE);
    if (SUCCEEDED(hr)) hr = grammar->SetRuleState(L"paused", nullptr, SPRS_INACTIVE);
    if (FAILED(hr)) {
        setErrorStatus(dataMutex_, status_, setupStage, hr);
        if (microphoneToken) microphoneToken->Release();
        if (grammar) grammar->Release();
        if (recognizer) recognizer->Release();
        if (context) context->Release();
        if (generatedGrammar) DeleteFileW(wideGrammarPath.c_str());
        CoUninitialize();
        return;
    }

    std::string microphoneName = "Windows default microphone";
    WCHAR* wideMicrophoneName = nullptr;
    HRESULT nameHr = microphoneToken->GetStringValue(nullptr, &wideMicrophoneName);
    if ((FAILED(nameHr) || !wideMicrophoneName || !*wideMicrophoneName) && wideMicrophoneName) {
        CoTaskMemFree(wideMicrophoneName);
        wideMicrophoneName = nullptr;
    }
    if (FAILED(nameHr) || !wideMicrophoneName || !*wideMicrophoneName) {
        nameHr = microphoneToken->GetStringValue(L"FriendlyName", &wideMicrophoneName);
    }
    if (SUCCEEDED(nameHr) && wideMicrophoneName) {
        const std::string resolvedName = toUtf8(wideMicrophoneName);
        if (!resolvedName.empty()) microphoneName = resolvedName;
        CoTaskMemFree(wideMicrophoneName);
    }
    microphoneToken->Release();
    microphoneToken = nullptr;

    const HRESULT speakerHr = CoCreateInstance(CLSID_SpVoice, nullptr, CLSCTX_ALL,
                                                IID_ISpVoice, reinterpret_cast<void**>(&speaker));
    if (FAILED(speakerHr)) SetStatus("Speech output unavailable; voice commands remain available");

    available_.store(false);
    SetStatus("Voice configured for " + microphoneName + "; microphone checked when gameplay starts");
    bool active = false;
    bool speechBusy = false;
    DWORD resumeListeningAt = 0;
    DWORD retryCaptureAt = 0;
    int grammarMode = -1;
    bool captureFailed = false;
    bool soundDetectedThisListen = false;
    unsigned long streamRecognitionSequence = recognitionSequence_.load();
    while (!stopRequested_.load()) {
        if (speechBusy && speaker && speaker->WaitUntilDone(0) == S_OK) {
            speechBusy = false;
            resumeListeningAt = GetTickCount() + 250;
        }
        std::string speechText;
        if (!speechBusy && speaker) {
            std::lock_guard<std::mutex> lock(queueMutex_);
            if (!speechRequests_.empty()) {
                speechText = speechRequests_.front();
                speechRequests_.pop_front();
            }
        }
        if (!speechText.empty() && speaker) {
            if (active) {
                const wchar_t* activeRule = grammarMode == 2 ? L"paused" : L"gameplay";
                hr = grammar->SetRuleState(activeRule, nullptr, SPRS_INACTIVE);
                active = false;
                listening_.store(false);
                if (FAILED(hr)) {
                    available_.store(false);
                    captureFailed = true;
                    retryCaptureAt = GetTickCount() + 1500;
                    setErrorStatus(dataMutex_, status_, "Microphone stop", hr);
                }
            }
            const std::wstring wideSpeech = toWide(speechText);
            const HRESULT speakHr = speaker->Speak(wideSpeech.c_str(), SPF_ASYNC | SPF_PURGEBEFORESPEAK, nullptr);
            if (SUCCEEDED(speakHr)) {
                speechBusy = true;
                SetStatus("Speaking instructions");
            } else {
                SetStatus("Speech output failed; on-screen instructions remain available");
            }
        }

        const int desiredGrammarMode = !enabled_.load() ? 0 :
            (gameplayActive_.load() ? 1 : (pausedControl_.load() ? 2 : 0));
        if (desiredGrammarMode != grammarMode) {
            if (active) {
                const wchar_t* activeRule = grammarMode == 2 ? L"paused" : L"gameplay";
                hr = grammar->SetRuleState(activeRule, nullptr, SPRS_INACTIVE);
                active = false;
                listening_.store(false);
                if (FAILED(hr)) {
                    available_.store(false);
                    captureFailed = true;
                    retryCaptureAt = GetTickCount() + 1500;
                    setErrorStatus(dataMutex_, status_, "Microphone stop", hr);
                }
            }
            hr = grammar->SetRuleState(L"gameplay", nullptr, SPRS_INACTIVE);
            if (SUCCEEDED(hr)) hr = grammar->SetRuleState(L"paused", nullptr, SPRS_INACTIVE);
            if (FAILED(hr)) {
                listening_.store(false);
                available_.store(false);
                captureFailed = true;
                retryCaptureAt = GetTickCount() + 1500;
                setErrorStatus(dataMutex_, status_, "Command grammar state", hr);
                grammarMode = desiredGrammarMode;
            } else {
                grammarMode = desiredGrammarMode;
                if (desiredGrammarMode == 0) {
                    captureFailed = false;
                    retryCaptureAt = 0;
                    if (!enabled_.load()) SetStatus("Voice off");
                    else if (available_.load()) SetStatus("Voice ready; starts in gameplay");
                    else SetStatus("Voice configured for " + microphoneName + "; microphone checked when gameplay starts");
                }
            }
        }

        const DWORD now = GetTickCount();
        if (captureFailed && desiredGrammarMode != 0 && !speechBusy &&
            static_cast<LONG>(now - retryCaptureAt) >= 0) {
            ISpObjectToken* retryMicrophoneToken = nullptr;
            hr = getDefaultAudioInputToken(&retryMicrophoneToken);
            if (SUCCEEDED(hr)) hr = recognizer->SetInput(retryMicrophoneToken, TRUE);
            if (retryMicrophoneToken) retryMicrophoneToken->Release();
            if (SUCCEEDED(hr)) hr = grammar->SetRuleState(L"gameplay", nullptr, SPRS_INACTIVE);
            if (SUCCEEDED(hr)) hr = grammar->SetRuleState(L"paused", nullptr, SPRS_INACTIVE);
            if (SUCCEEDED(hr)) {
                captureFailed = false;
                grammarMode = -1;
                resumeListeningAt = now + 250;
                retryCaptureAt = 0;
                SetStatus("Reconnected to Windows default microphone; resuming voice control");
            } else {
                available_.store(false);
                listening_.store(false);
                retryCaptureAt = now + 2500;
                setErrorStatus(dataMutex_, status_, "Microphone reconnect", hr);
            }
        }

        const bool shouldListen = desiredGrammarMode != 0 && !speechBusy && !captureFailed &&
            static_cast<LONG>(GetTickCount() - resumeListeningAt) >= 0;
        if (shouldListen != active) {
            const wchar_t* activeRule = desiredGrammarMode == 2 ? L"paused" : L"gameplay";
            hr = grammar->SetRuleState(activeRule, nullptr,
                                       shouldListen ? SPRS_ACTIVE : SPRS_INACTIVE);
            if (FAILED(hr)) {
                listening_.store(false);
                active = false;
                available_.store(false);
                captureFailed = true;
                retryCaptureAt = GetTickCount() + 1500;
                setErrorStatus(dataMutex_, status_, shouldListen ? "Microphone capture" : "Microphone stop", hr);
            } else {
                active = shouldListen;
                listening_.store(active);
                if (active) {
                    available_.store(true);
                    soundDetectedThisListen = false;
                }
                if (!speechBusy) {
                    if (active && desiredGrammarMode == 2) SetStatus("Paused; say Resume");
                    else if (active) SetStatus("Listening");
                    else if (enabled_.load() && available_.load()) SetStatus("Voice ready; starts in gameplay");
                    else if (!enabled_.load()) SetStatus("Voice off");
                }
            }
        }

        const DWORD waitResult = WaitForSingleObject(context->GetNotifyEventHandle(), 50);
        if (waitResult != WAIT_OBJECT_0) continue;
        SPEVENT event = {};
        ULONG fetched = 0;
        while (SUCCEEDED(context->GetEvents(1, &event, &fetched)) && fetched > 0) {
            if (event.eEventId == SPEI_RECOGNITION && event.lParam && listening_.load()) {
                ISpRecoResult* result = reinterpret_cast<ISpRecoResult*>(event.lParam);
                WCHAR* text = nullptr;
                if (SUCCEEDED(result->GetText(SP_GETWHOLEPHRASE, SP_GETWHOLEPHRASE, TRUE, &text, nullptr)) && text) {
                    float confidence = 1.0f;
                    SPPHRASE* phrase = nullptr;
                    if (SUCCEEDED(result->GetPhrase(&phrase)) && phrase) {
                        confidence = phrase->Rule.SREngineConfidence;
                        CoTaskMemFree(phrase);
                    }
                    PublishRecognized(text, confidence);
                    CoTaskMemFree(text);
                }
            } else if (event.eEventId == SPEI_FALSE_RECOGNITION && listening_.load()) {
                SetStatus("No command recognized; try again");
            } else if (event.eEventId == SPEI_INTERFERENCE && listening_.load()) {
                SetStatus("Microphone interference; check input volume and background noise");
            } else if (event.eEventId == SPEI_SOUND_START && listening_.load() && !soundDetectedThisListen) {
                soundDetectedThisListen = true;
                SetStatus("Microphone sound detected; processing command");
            } else if (event.eEventId == SPEI_END_SR_STREAM && listening_.load()) {
                const HRESULT streamResult = static_cast<HRESULT>(event.lParam);
                char streamMessage[192];
                sprintf_s(streamMessage, "Microphone stream ended (0x%08lx, flags=0x%08lx); reconnecting",
                          static_cast<unsigned long>(streamResult), static_cast<unsigned long>(event.wParam));
                const unsigned long recognizedSequence = recognitionSequence_.load();
                if (SUCCEEDED(streamResult)) {
                    // SAPI can close an input segment normally after speech. Keep
                    // the recognizer and grammar, then resume listening briefly
                    // after the closed segment instead of resetting mic capture.
                    active = false;
                    listening_.store(false);
                    resumeListeningAt = GetTickCount() + 120;
                    soundDetectedThisListen = false;
                    if (recognizedSequence == streamRecognitionSequence) SetStatus(streamMessage);
                    streamRecognitionSequence = recognizedSequence;
                } else {
                    active = false;
                    listening_.store(false);
                    available_.store(false);
                    captureFailed = true;
                    retryCaptureAt = GetTickCount() + 1500;
                    grammarMode = -1;
                    setErrorStatus(dataMutex_, status_, "Microphone audio stream", streamResult);
                    streamRecognitionSequence = recognizedSequence;
                }
            }
            if (event.elParamType == SPET_LPARAM_IS_POINTER && event.lParam) {
                reinterpret_cast<IUnknown*>(event.lParam)->Release();
            } else if (event.elParamType == SPET_LPARAM_IS_STRING && event.lParam) {
                CoTaskMemFree(reinterpret_cast<void*>(event.lParam));
            }
            fetched = 0;
        }
    }

    if (active) {
        const wchar_t* activeRule = grammarMode == 2 ? L"paused" : L"gameplay";
        grammar->SetRuleState(activeRule, nullptr, SPRS_INACTIVE);
    }
    listening_.store(false);
    available_.store(false);
    if (speaker) {
        speaker->Speak(L"", SPF_PURGEBEFORESPEAK, nullptr);
        speaker->Release();
    }
    if (grammar) grammar->Release();
    if (recognizer) recognizer->Release();
    if (context) context->Release();
    if (generatedGrammar) DeleteFileW(wideGrammarPath.c_str());
    CoUninitialize();
    SetStatus("Voice stopped");
}

const char* CommandName(VoiceCommand command) {
    switch (command) {
        case VoiceCommand::StartGame: return "start game";
        case VoiceCommand::EnterSkillLab: return "skill lab";
        case VoiceCommand::SelectMission: return "select mission";
        case VoiceCommand::StartInspection: return "start inspection";
        case VoiceCommand::ConfirmInspection: return "confirm inspection";
        case VoiceCommand::MoveLeft: return "move left";
        case VoiceCommand::MoveRight: return "move right";
        case VoiceCommand::MoveForward: return "move forward";
        case VoiceCommand::MoveBackward: return "move backward";
        case VoiceCommand::Center: return "center";
        case VoiceCommand::Jump: return "jump";
        case VoiceCommand::JumpForward: return "jump forward";
        case VoiceCommand::JumpBackward: return "jump backward";
        case VoiceCommand::JumpLeft: return "jump left";
        case VoiceCommand::JumpRight: return "jump right";
        case VoiceCommand::RunJumpForward: return "run + jump forward";
        case VoiceCommand::RunJumpLeft: return "run + move left + jump";
        case VoiceCommand::RunJumpRight: return "run + move right + jump";
        case VoiceCommand::BackwardJump: return "move backward + jump";
        case VoiceCommand::Slide: return "slide";
        case VoiceCommand::Sprint: return "run";
        case VoiceCommand::Dash: return "dash";
        case VoiceCommand::Climb: return "climb";
        case VoiceCommand::Stop: return "stop";
        case VoiceCommand::Pause: return "pause";
        case VoiceCommand::Resume: return "resume";
        case VoiceCommand::Restart: return "restart";
        case VoiceCommand::RepeatInstructions: return "repeat instructions";
        case VoiceCommand::Hint: return "hint";
        case VoiceCommand::ExplainTask: return "explain task";
        case VoiceCommand::ShowProgress: return "show progress";
        default: return "unknown";
    }
}

} // namespace voice
} // namespace skyline
