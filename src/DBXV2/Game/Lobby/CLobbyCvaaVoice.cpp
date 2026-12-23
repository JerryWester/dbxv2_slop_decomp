#include "Game/Lobby/CLobbyCvaaVoice.h"

#include "Game/Lobby/CLobbySound.h"
#include "Game/Sound/Handle.h"
#include "Game/Sound/System.h"

namespace XG {
namespace Game {
namespace Sound {
Handle* CreateHandle(int bank, int keep_playing);  // 0x140362760
}
namespace Menu {
void sub_140363bf0(void* handle);  // releases a sound
}

namespace Lobby {

namespace {

// The cues of the notices and of the messages; the first message is cue 5.
const int kNoticeCues[] = {4, 2, 3};
const int kMessageCues[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 13, 14, 17, 18, 19, 20, 21, 22, 25, 77};
const int kFirstMessageCue = 5;

}  // namespace

inline CvaaSpeech::~CvaaSpeech() {
    if (m_handle0 != nullptr) {
        m_handle0->StopWithReleaseTime(500);
        Menu::sub_140363bf0(m_handle0);
    }
}

CLobbyCvaaVoice::CLobbyCvaaVoice()
    : m_enabled8(0), m_speech_enabledc(0), m_ducking10(0), m_use_table14(0), m_bank18(-1), m_volume1c(1.0f),
      m_volume20(0.0f), m_duck24(0.45f), m_duck28(1.0f), m_handle38(nullptr), m_last_cue40(-1), m_wait44(0.0f) {}

inline CLobbyCvaaVoice::~CLobbyCvaaVoice() {
    ClearRequests();
    if (m_speech30->m_handle0 != nullptr) {
        m_speech30->m_handle0->StopWithReleaseTime(0);
        Menu::sub_140363bf0(m_speech30->m_handle0);
        m_speech30->m_handle0 = nullptr;
    }
    if (m_handle38 != nullptr) {
        m_handle38->StopWithReleaseTime(0);
        Menu::sub_140363bf0(m_handle38);
        m_handle38 = nullptr;
    }
    Sound::System::GetInstancePtr()->ReleaseBank(m_bank18);
    m_bank18 = -1;
}

inline int CLobbyCvaaVoice::GetMessageCue(int message) const {
    if (m_use_table14) {
        message = kMessageCues[message];
    }
    return message + kFirstMessageCue;
}

void CLobbyCvaaVoice::RequestMessage(int message, const char* speaker) {
    if (!m_speech_enabledc) {
        return;
    }
    const std::string name(speaker);
    m_requests48.emplace(GetMessageCue(message), std::hash<std::string>()(name), m_speech30->m_time18);
}

void CLobbyCvaaVoice::RequestMessage(int message, const wchar_t* speaker) {
    if (!m_speech_enabledc) {
        return;
    }
    const std::wstring name(speaker);
    m_requests48.emplace(GetMessageCue(message), std::hash<std::wstring>()(name), m_speech30->m_time18);
}

void CLobbyCvaaVoice::LoadBank() {
    m_bank18 = 0x282;
    Sound::System* system = Sound::System::GetInstancePtr();
    if (!system->IsRuntimeBankLoaded(m_bank18)) {
        system->RequestBank(m_bank18, "VOX/Sys/CAR_CVAA", 1);
    }
}

void CLobbyCvaaVoice::PlayFirst() {
    if (!m_enabled8) {
        return;
    }
    const int last = m_last_cue40;
    m_last_cue40 = 1;
    if (last == 1) {
        return;
    }
    if (m_handle38 != nullptr) {
        m_handle38->StopWithReleaseTime(0);
        Menu::sub_140363bf0(m_handle38);
        m_handle38 = nullptr;
    }
    if (m_handle38 == nullptr) {
        m_handle38 = Sound::CreateHandle(m_bank18, 0);
    }
    if (m_handle38 != nullptr) {
        m_handle38->ApplyVolume(m_volume20 * m_volume1c);
        m_handle38->PlayCue(1, 0, 1, 0, 0);
    }
}

void CLobbyCvaaVoice::PlayNotice(int notice) {
    if (m_enabled8 && notice >= 0 && notice <= 2) {
        Play(kNoticeCues[notice]);
    }
}

void CLobbyCvaaVoice::PlayMessage(int message) {
    if (m_enabled8) {
        Play(GetMessageCue(message));
    }
}

void CLobbyCvaaVoice::Play(int cue) {
    if (!m_enabled8) {
        return;
    }
    const int last = m_last_cue40;
    m_last_cue40 = cue;
    if (last == 1) {
        return;
    }
    if (m_handle38 != nullptr) {
        m_handle38->StopWithReleaseTime(0);
        Menu::sub_140363bf0(m_handle38);
        m_handle38 = nullptr;
    }
    if (m_handle38 == nullptr) {
        m_handle38 = Sound::CreateHandle(m_bank18, 0);
    }
    if (m_handle38 != nullptr) {
        m_handle38->ApplyVolume(m_volume20 * m_volume1c);
        m_handle38->PlayCue(cue, 0, 1, 0, 0);
    }
}

void CLobbyCvaaVoice::ClearRequests() {
    std::queue<CvaaRequest>().swap(m_requests48);
    m_last70.clear();
}

void CLobbyCvaaVoice::StartDucking() {
    if (m_enabled8) {
        m_ducking10 = 1;
    }
}

inline void CLobbyCvaaVoice::EndDucking() {
    if (m_enabled8) {
        m_ducking10 = 0;
    }
}

void CLobbyCvaaVoice::StopPlaying() {
    if (m_enabled8 && m_handle38 != nullptr) {
        m_handle38->StopWithReleaseTime(0);
        EndDucking();
    }
}

void CLobbyCvaaVoice::Update(const float& elapsed) {
    if (m_speech_enabledc == 1) {
        UpdateRequests(elapsed);
    }
    if (m_speech30->m_handle0 != nullptr && m_handle38 != nullptr) {
        if (m_speech30->m_handle0->IsStatusTwo() && m_handle38->IsStatusTwo() && m_ducking10) {
            if (m_handle38 != nullptr && m_speech30->m_handle0 != nullptr) {
                m_handle38->ApplyVolume(m_volume1c * m_volume20 * m_duck24);
                m_speech30->m_handle0->ApplyVolume(m_volume1c * m_volume20 * m_duck28);
            }
        } else if (m_speech30->m_handle0->IsStatusTwo() || m_handle38->IsStatusTwo()) {
            if (m_handle38 != nullptr && m_speech30->m_handle0 != nullptr) {
                m_handle38->ApplyVolume(m_volume1c * m_volume20);
                m_speech30->m_handle0->ApplyVolume(m_volume1c * m_volume20);
            }
        }
    }
}

inline void CLobbyCvaaVoice::Speak(int cue) {
    if (!m_speech_enabledc) {
        return;
    }
    m_speech30->m_length8 = CLobbySound::GetInstance()->GetCueLength(m_bank18, cue) * 0.001f;
    m_speech30->m_startc = m_speech30->m_time18;
    if (m_speech30->m_handle0 != nullptr) {
        m_speech30->m_handle0->StopWithReleaseTime(0);
        Menu::sub_140363bf0(m_speech30->m_handle0);
        m_speech30->m_handle0 = nullptr;
    }
    if (m_speech30->m_handle0 == nullptr) {
        m_speech30->m_handle0 = Sound::CreateHandle(m_bank18, 0);
    }
    if (m_speech30->m_handle0 != nullptr) {
        m_speech30->m_handle0->ApplyVolume(m_volume20 * m_volume1c);
        m_speech30->m_handle0->PlayCue(cue, 0, 1, 0, 0);
    }
}

// Whether the speaker said the same just now.
inline bool CLobbyCvaaVoice::IsRepeated(const CvaaRequest request) {
    if (m_last70.find(request.m_speaker8) != m_last70.end()) {
        const CvaaRequest& last = m_last70.at(request.m_speaker8);
        if (request.m_time10 - last.m_time10 < m_speech30->m_repeat14 && request.m_cue0 == last.m_cue0) {
            return true;
        }
    }
    return false;
}

inline bool CLobbyCvaaVoice::IsTooOld(const CvaaRequest request) {
    return m_speech30->m_time18 - request.m_time10 > m_speech30->m_max_wait10;
}

inline void CLobbyCvaaVoice::Remember(const CvaaRequest request) {
    if (m_last70.find(request.m_speaker8) == m_last70.end()) {
        m_last70.emplace(request.m_speaker8, request);
    } else {
        m_last70.at(request.m_speaker8) = request;
    }
}

void CLobbyCvaaVoice::UpdateRequests(const float& elapsed) {
    CvaaSpeech* speech = m_speech30.get();
    speech->m_time18 += elapsed;
    if (m_requests48.empty()) {
        return;
    }
    if (speech->m_handle0 != nullptr && speech->m_handle0->IsStatusTwo()) {
        return;
    }
    // Drop repeated lines and those that waited too long.
    while (!m_requests48.empty() && (IsRepeated(m_requests48.front()) || IsTooOld(m_requests48.front()))) {
        m_requests48.pop();
    }
    if (m_requests48.empty()) {
        return;
    }
    if (m_wait44 < 0.1f) {
        m_wait44 += elapsed;
        return;
    }
    Remember(m_requests48.front());
    Speak(m_requests48.front().m_cue0);
    m_requests48.pop();
    m_wait44 = 0.0f;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
