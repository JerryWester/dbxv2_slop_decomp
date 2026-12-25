#include "XG/Heap.h"
#include "Game/Common/DemoLauncher.h"
#include "Game/Common/CmnDemoPlayer.h"
#include "Game/Common/ScrFade.h"
#include <string>

namespace std {
extern template void basic_string<char>::reserve(size_type);  // 0x1402aec60
}

namespace XG { namespace Game {
namespace Sound {
int CreateAndResolveCue(int bank, void* cue, int tag, void* source, void* velocity, void* listener, void* forward,
                        float maximum, int priority, int bypass, int flags);  // 0x140363af0
}
namespace Common {

// Retail has Release as a function and expands the same body in the constructor, the destructor
// and Initialize.
inline void DemoLauncher::ReleaseImpl() {
    m_setting00.Clear();
    if (m_player50 != nullptr) {
        delete m_player50;
        m_player50 = nullptr;
    }
    m_flags58 = 0;
}

DemoLauncher::DemoLauncher() : m_player50(nullptr), m_unk5c(2.5f), m_unk60(2.5f) {
    ReleaseImpl();
    m_player50 = XG_NEW CmnDemoPlayer();
    m_flags58 |= kFlagInitialized;
}

DemoLauncher::~DemoLauncher() {
    ReleaseImpl();
}

void DemoLauncher::Release() {
    ReleaseImpl();
}

void DemoLauncher::Initialize() {
    ReleaseImpl();
    m_player50 = XG_NEW CmnDemoPlayer();
    m_flags58 |= kFlagInitialized;
}

int DemoLauncher::IsReturned() {
    if ((m_flags58 & kFlagInitialized) && (m_flags58 & kFlagStarted) && (m_flags58 & kFlagPlaying) &&
        m_player50 != nullptr) {
        ScrFade* fade = ScrFade::GetInstancePtr();
        if (fade == nullptr || fade->IsFadeInFinished()) return m_player50->sub_1402b0fb0();
    }
    return 0;
}

int DemoLauncher::IsPrepared() {
    if (!(m_flags58 & kFlagInitialized)) return 0;
    if (!(m_flags58 & kFlagStarted)) return 0;
    if (m_player50 == nullptr) return 0;
    return m_player50->sub_1401d0e60();
}

int DemoLauncher::IsActive() {
    if (!(m_flags58 & kFlagInitialized)) return 0;
    if (!(m_flags58 & kFlagStarted)) return 0;
    if (!(m_flags58 & kFlagPlaying)) return 0;
    if (m_player50 == nullptr) return 0;
    return m_player50->sub_1402b0fc0();
}

int DemoLauncher::IsFadedOut() {
    if ((m_flags58 & kFlagInitialized) && (m_flags58 & kFlagStarted) && m_player50 != nullptr) {
        ScrFade* fade = ScrFade::GetInstancePtr();
        if (fade != nullptr) return fade->IsFadeOutFinished();
    }
    return 0;
}

void DemoLauncher::Play() {
    if ((m_flags58 & kFlagInitialized) && (m_flags58 & kFlagStarted) && m_player50 != nullptr &&
        m_player50->sub_1401d0e60()) {
        m_player50->sub_1402b0fd0();
        if (!m_setting00.m_text20.empty()) {
            Sound::CreateAndResolveCue(1, const_cast<char*>(m_setting00.m_text20.c_str()), 0, nullptr, nullptr,
                                       nullptr, nullptr, -1.0f, 0, 0, 0);
        }
        m_flags58 |= kFlagPlaying;
    }
}

void DemoLauncher::Prepare() {
    if ((m_flags58 & kFlagInitialized) && (m_flags58 & kFlagStarted) && m_player50 != nullptr) {
        std::string path = m_setting00.m_text00 + "/" + m_setting00.m_text00;
        m_player50->sub_1402b06c0(path.c_str(), m_setting00.m_value40, CmnDemoPlayer::LOAD_SCREEN_1);
    }
}

void DemoLauncher::SetSetting(int value) {
    if ((m_flags58 & kFlagInitialized) && (m_flags58 & kFlagStarted) && m_player50 != nullptr) {
        m_player50->sub_1402b1100(value);
    }
}

void DemoLauncher::Reset() {
    m_player50->sub_1402b0440();
    m_setting00.Clear();
    m_flags58 &= ~0xe;
}

void DemoLauncher::Finish() {
    if ((m_flags58 & kFlagInitialized) && m_player50 != nullptr) {
        m_player50->sub_1402b1180();
        Reset();
    }
}
}}}  // namespace XG::Game::Common
