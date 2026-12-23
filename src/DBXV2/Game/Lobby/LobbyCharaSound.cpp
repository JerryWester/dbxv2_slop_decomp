#include "Game/Lobby/ILobbyChara.h"

#include "Game/Sound/Handle.h"

namespace XG {
namespace Game {
namespace Menu {
void sub_140363bf0(void* handle);  // 0x140363bf0 releases a handle
}

namespace Lobby {

inline void LobbyCharaSound::Entry::Release() {
    if (m_handle != nullptr) {
        Menu::sub_140363bf0(m_handle);
        m_handle = nullptr;
    }
    m_unk08 = 0;
    m_cue = -1;
}

LobbyCharaSound::LobbyCharaSound(ILobbyChara* chara) : m_chara00(chara), m_unk08(-1), m_unk0c(-1), m_muted90(0) {}

LobbyCharaSound::~LobbyCharaSound() {
    for (int i = 0; i < 4; ++i) {
        m_sounds10[i].Release();
    }
    for (int i = 0; i < 4; ++i) {
        m_sounds50[i].Release();
    }
    m_muted90 = 0;
}

int LobbyCharaSound::sub_1404a1810(int arg1, int cue) {
    for (int i = 0; i < 4; ++i) {
        if (m_sounds10[i].m_handle != nullptr && m_sounds10[i].m_unk08 == arg1 && m_sounds10[i].m_cue == cue) {
            Sound::Handle* handle = m_sounds10[i].m_handle;
            return handle != nullptr ? !handle->IsStopped() : 0;
        }
    }
    return 0;
}

void LobbyCharaSound::sub_1404a1870(int arg1, int cue, int arg3) {
    Eva::EmVector position = m_chara00->sub_140487df0();
    sub_1404a1900(arg1, cue, position, m_chara00->m_forward930, arg3);
}

void LobbyCharaSound::sub_1404a1cd0(int muted) {
    float volume = muted ? 0.0f : 1.0f;
    for (int i = 0; i < 4; ++i) {
        if (m_sounds10[i].m_handle != nullptr) {
            m_sounds10[i].m_handle->ApplyVolume(volume);
        }
    }
    for (int i = 0; i < 4; ++i) {
        if (m_sounds50[i].m_handle != nullptr) {
            m_sounds50[i].m_handle->ApplyVolume(volume);
        }
    }
    m_muted90 = muted;
}

void LobbyCharaSound::sub_1404a1d70(int arg1, int cue, int releaseMs) {
    for (int i = 0; i < 4; ++i) {
        if (m_sounds10[i].m_handle != nullptr && m_sounds10[i].m_unk08 == arg1 && m_sounds10[i].m_cue == cue) {
            if (releaseMs > 0) {
                m_sounds10[i].m_handle->StopWithReleaseTime(releaseMs);
            } else {
                m_sounds10[i].m_handle->StopImmediately();
            }
        }
    }
}

void LobbyCharaSound::sub_1404a1df0() {
    for (int i = 0; i < 4; ++i) {
        if (m_sounds10[i].m_handle != nullptr) {
            m_sounds10[i].m_handle->StopWithReleaseTime(500);
        }
    }
}

void LobbyCharaSound::sub_1404a1e30() {
    for (int i = 0; i < 4; ++i) {
        Entry& sound = m_sounds50[i];
        if (sound.m_handle != nullptr) {
            sound.m_handle->StopWithReleaseTime(500);
            sound.m_cue = -1;
        }
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
