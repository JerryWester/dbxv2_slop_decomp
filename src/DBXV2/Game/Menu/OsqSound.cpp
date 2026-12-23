#include "XG/Heap.h"
#include "Game/Menu/OsqSound.h"
#include "Game/Sound/Handle.h"
#include "Game/Sound/System.h"

namespace XG { namespace Game {
extern Sound::System* g_1415681f0;

namespace Sound {
int CreateAndPlayCue(int bank, int cue, int tag, void* source, void* velocity, void* listener, void* forward,
                     float maximum, int unused40, int unused48, int flags);
Handle* CreateHandle(int cue, int keep_playing);
void StopBankType(int bank_type, int release_ms);
}

namespace Menu {
// The sounds of the window: opened and closed.
extern const char* const g_osq_se_names_1414bf2c8[2];

enum { kBankTypeBgm = 1, kBankMenuSe = 0x20, kBankBgm = 0x1a9 };

OsqSound::OsqSound() : m_is_requested08(0), m_is_created0c(0), m_is_playing10(0), m_handle18(nullptr) {}

OsqSound::~OsqSound() { Release(); }

void OsqSound::PlayBgm(int block) {
    Sound::StopBankType(kBankTypeBgm, 0);
    Sound::CreateAndPlayCue(kBankBgm, 0, 0, nullptr, nullptr, nullptr, nullptr, -1.0f, block, 0, 0);
    m_is_playing10 = 1;
}

void OsqSound::StopBgm(int time) {
    Sound::StopBankType(kBankTypeBgm, time);
    m_is_playing10 = 0;
}

void OsqSound::Create() {
    if (m_is_playing10) {
        Sound::StopBankType(kBankTypeBgm, 0);
        m_is_playing10 = 0;
    }
    if (m_handle18) {
        sub_140363bf0(m_handle18);
        m_handle18 = nullptr;
    }
    m_is_created0c = 0;
    m_handle18 = Sound::CreateHandle(kBankMenuSe, 0);
    m_is_created0c = 1;
}

int OsqSound::IsLoaded() {
    if (m_is_requested08) {
        Sound::System* system = g_1415681f0;
        if (system->IsRuntimeBankLoaded(kBankBgm) && system->IsRuntimeBankLoaded(kBankMenuSe)) return 1;
    }
    return 0;
}

void OsqSound::Request() {
    Release();
    g_1415681f0->RequestBank(kBankBgm, "BGM/CAR_TU6_Add_BGM", 1);
    g_1415681f0->RequestBank(kBankMenuSe, "SE/Sys/Lobby/CAR_LOBBY_MENU_SE", 0);
    m_is_requested08 = 1;
}

void OsqSound::Release() {
    if (m_is_playing10) {
        Sound::StopBankType(kBankTypeBgm, 0);
        m_is_playing10 = 0;
    }
    if (m_handle18) {
        sub_140363bf0(m_handle18);
        m_handle18 = nullptr;
    }
    m_is_created0c = 0;
    if (m_is_requested08) {
        g_1415681f0->ReleaseBank(kBankMenuSe);
        g_1415681f0->ReleaseBank(kBankBgm);
    }
    m_is_requested08 = 0;
}

int OsqSound::IsStopped() {
    if (m_handle18) return m_handle18->IsStopped();
    return 1;
}

void OsqSound::PlaySe(int index) {
    if (m_handle18) m_handle18->ResolveAndPlay(const_cast<char*>(g_osq_se_names_1414bf2c8[index]), 0, 0, 0, 0);
}
}}}  // namespace XG::Game::Menu
