#include "Game/Lobby/CLobbySound.h"

#include <string>

#include <cstring>

#include "Game/Common/CSoundPlay.h"
#include "Game/Sound/Handle.h"
#include "Game/Sound/System.h"
#include "XG/Heap.h"

int sub_140992cdc(void* cueSheet, int cue, void* info);  // CRI, fills in the facts of a cue
int sub_1402ab540(char* destination, std::size_t capacity, const char* format, ...);

namespace XG {
namespace Game {
namespace Event {
struct EditService {
    void Refresh();
};
extern EditService* g_141568330;
extern EditService* g_141568338;
}  // namespace Event

namespace Sound {
Handle* CreateHandle(int cue, int keep_playing);  // 0x140362760
}

namespace Lobby {

namespace {

struct Instructor {
    int m_charaId;
    int m_unk04;
    int m_unk08;
    char m_code[4];
    int m_unk10;
    int m_unk14;
    int m_unk18;
};

const Instructor kInstructors[4] = {
    {410, 0x40000, 4, {'S', 0, 'K', 'M'}, 72, 0, 0},
    {411, 0x80000, 5, {'S', 0, 'B', 'S'}, 67, 0, 260},
    {412, 0x20000, 6, {'U', 0, 'M', 'K'}, 83, 1, 90},
    {413, 0x10000, 7, {'U', 0, 'J', 'S'}, 84, 1, 151},
};

// The info block of a cue; only the length is read.
struct CueInfo {
    unsigned char m_unk00[0x18];
    long long m_length;
    unsigned char m_unk20[0x70];
};

inline int FindInstructor(int charaId) {
    for (unsigned int i = 0; i < 4; ++i) {
        if (kInstructors[i].m_charaId == charaId) {
            return i;
        }
    }
    return -1;
}

inline int IsRegistered(Sound::Handle* handle) {
    int status = 0;
    Sound::QueryHandleRegistration(&status, handle);
    return status;
}

}  // namespace

CLobbySound::CLobbySound() : m_unk11c(0), m_instructors(0) {
    m_music[0] = nullptr;
    m_music[1] = nullptr;
    m_musicSlot = 0;
    m_musicId = -1;
    m_unkd0 = 0;
    m_bankd4 = -1;
    m_bankd8 = -1;
    m_bankdc = -1;
    m_banke0 = -1;
    m_banke4 = -1;
    m_banke8 = -1;
    m_bankf8 = -1;
    m_bankfc = -1;
    m_bankec = -1;
    m_bankf0 = -1;
    m_bankf4 = -1;
    m_bank100 = -1;
    m_bank104 = -1;
    m_bank108 = -1;
    m_muted = 0;
    m_blocked = 0;
    m_duckState = 0;
    m_duckLevel = 0.0f;
}

void CLobbySound::Play(LobbySoundRequest* request, int restart) {
    if (restart || request->m_restart0c == 1) {
        MonitorLock lock(m_monitor);
        PlayingMap::iterator it = m_playing.find(request->m_name);
        if (it != m_playing.end()) {
            Sound::Handle* handle = it->second.m_handle;
            handle->PlayCue(request->m_cue, request->m_playMode, 0, 0, 0);
            handle->ApplyVolume(request->m_volume);
            handle->SetFadeScale(request->m_fadeScale);
            return;
        }
    }
    AddRequest(request);
}

void CLobbySound::AddRequest(LobbySoundRequest* request) {
    if (request->m_name[0] != '\0') {
        if (FindPlaying(request->m_name) || FindRequested(request->m_name)) {
            return;
        }
    }
    if (m_blocked) {
        return;
    }
    LobbySoundRequest* copy = new (nullptr, -1, nullptr) LobbySoundRequest(*request);
    MonitorLock lock(m_monitor);
    m_requests.push_back(copy);
}

void CLobbySound::Clear() {
    {
        MonitorLock lock(m_monitor);
        for (unsigned int i = 0; i < m_requests.size(); ++i) {
            if (m_requests[i] != nullptr) {
                delete m_requests[i];
                m_requests[i] = nullptr;
            }
        }
        std::vector<LobbySoundRequest*>().swap(m_requests);
    }
    Release();
}

void CLobbySound::StopMusic(int releaseMs) {
    Sound::Handle* handle = m_musicSlot == 1 ? m_music[0] : m_music[1];
    if (handle != nullptr) {
        handle->StopWithReleaseTime(releaseMs);
    }
}

void CLobbySound::FadeMusic(int fadeIn, int duration) {
    Sound::Handle* handle = m_musicSlot == 1 ? m_music[0] : m_music[1];
    if (handle != nullptr) {
        if (!fadeIn) {
            handle->BeginFadeOut(duration);
        } else {
            handle->BeginFadeIn(duration);
        }
    }
}

int CLobbySound::GetInstructorBank(int charaId) {
    int index = FindInstructor(charaId);
    if (index < 0) {
        return -1;
    }
    return 0x1ae + index;
}

int CLobbySound::GetInstructorVoiceBank(int charaId, int index, int kind) {
    int instructor = FindInstructor(charaId);
    if (instructor < 0) {
        return -1;
    }
    return (kind == 1 ? 0x1b2 : 0x1ee) + index + instructor * 15;
}

long long CLobbySound::GetCueLength(int bank, int cue) {
    long long length = -1;
    Sound::Handle* handle = Sound::CreateHandle(bank, 0);
    if (handle != nullptr) {
        CueInfo info;
        if (sub_140992cdc(handle->GetOwner(), cue, &info)) {
            length = info.m_length;
        }
        Menu::sub_140363bf0(handle);
    }
    return length;
}

int CLobbySound::IsMusicStopped() {
    Sound::Handle* handle = m_musicSlot == 1 ? m_music[0] : m_music[1];
    if (handle != nullptr) {
        return handle->IsStopped();
    }
    return 1;
}

int CLobbySound::IsPlaying(const std::string& name) {
    MonitorLock lock(m_monitor);
    PlayingMap::iterator it = m_playing.find(name);
    if (it != m_playing.end()) {
        return 1;
    }
    return 0;
}

int CLobbySound::IsRequested(const char* name) {
    MonitorLock lock(m_monitor);
    for (std::vector<LobbySoundRequest*>::iterator it = m_requests.begin(); it != m_requests.end(); ++it) {
        if (strcmp((*it)->m_name, name) == 0) {
            return 1;
        }
    }
    return 0;
}

int CLobbySound::AreBanksLoaded() { return Sound::System::GetInstancePtr()->ArePendingBanksEmpty(); }

void CLobbySound::ReleaseMusic() {
    if (m_musicId >= 83 && m_musicId <= 86) {
        Event::g_141568338->Refresh();
        Event::g_141568330->Refresh();
    }
    Sound::Handle* first = m_music[0];
    m_musicSlot = 0;
    m_musicId = -1;
    if (first != nullptr) {
        first->StopWithReleaseTime(0);
        Menu::sub_140363bf0(m_music[0]);
        m_music[0] = nullptr;
    }
    Sound::Handle* second = m_music[1];
    if (second != nullptr) {
        second->StopWithReleaseTime(0);
        Menu::sub_140363bf0(m_music[1]);
        m_music[1] = nullptr;
    }
    m_cross.Clear();
}

void CLobbySound::ReleaseVoiceBanks() {
    Sound::System* system = Sound::System::GetInstancePtr();
    MonitorLock lock(m_monitor);
    // The game does not advance past a request of another bank.
    for (std::vector<LobbySoundRequest*>::iterator it = m_requests.begin(); it != m_requests.end();) {
        if ((*it)->m_bank == m_bankf0 || (*it)->m_bank == m_bankf8) {
            if (*it != nullptr) {
                delete *it;
                *it = nullptr;
            }
            it = m_requests.erase(it);
        }
    }
    for (PlayingMap::iterator it = m_playing.begin(); it != m_playing.end(); ++it) {
        if (IsRegistered(it->second.m_handle)) {
            int bank = it->second.m_handle->GetCueId();
            if (bank == m_bankf0 || bank == m_bankf8) {
                it->second.m_handle->StopWithReleaseTime(500);
                Menu::sub_140363bf0(it->second.m_handle);
            }
        }
    }
    if (m_bankf0 != -1) {
        system->ReleaseBank(m_bankf0);
    }
    m_bankf0 = -1;
    if (m_bankf4 != -1) {
        system->ReleaseBank(m_bankf4);
    }
    m_bankf4 = -1;
    if (m_bankf8 != -1) {
        system->ReleaseBank(m_bankf8);
    }
    m_bankf8 = -1;
}

void CLobbySound::Release() {
    Sound::System* system = Sound::System::GetInstancePtr();
    ReleaseMusic();
    Common::CSoundPlay::GetInstancePtr()->FadeOut(500);
    for (PlayingMap::iterator it = m_playing.begin(); it != m_playing.end(); ++it) {
        if (IsRegistered(it->second.m_handle)) {
            it->second.m_handle->StopWithReleaseTime(500);
            Menu::sub_140363bf0(it->second.m_handle);
        }
    }
    Sound::StopAndCollectHandles();
    PlayingMap& playing = m_playing;
    PlayingMap().swap(playing);
    Sound::StopBankType(-1, 0);
    if (m_instructors) {
        for (unsigned int i = 0; i < 4; ++i) {
            system->ReleaseBank(0x1ae + i);
        }
        for (unsigned int kind = 0; kind < 2; ++kind) {
            for (unsigned int i = 0; i < 4; ++i) {
                for (unsigned int k = 0; k < 15; ++k) {
                    system->ReleaseBank((kind != 1 ? 0x1b2 : 0x1ee) + i * 15 + k);
                }
            }
        }
    }
    for (unsigned int kind = 0; kind < 2; ++kind) {
        for (unsigned int k = 0; k < 15; ++k) {
            system->ReleaseBank((kind != 1 ? 0x17c : 0x18b) + k);
        }
    }
    if (m_bankf0 != -1) {
        system->ReleaseBank(m_bankf0);
    }
    if (m_bankf4 != -1) {
        system->ReleaseBank(m_bankf4);
    }
    if (m_bankf8 != -1) {
        system->ReleaseBank(m_bankf8);
    }
    system->ReleaseBank(m_bankec);
    system->ReleaseBank(m_banke8);
    system->ReleaseBank(m_bankfc);
    system->ReleaseBank(m_banke4);
    system->ReleaseBank(m_banke0);
    system->ReleaseBank(m_bankdc);
    system->ReleaseBank(m_bankd8);
    system->ReleaseBank(m_bankd4);
    m_bankd4 = -1;
    m_bankd8 = -1;
    m_bankdc = -1;
    m_banke0 = -1;
    m_banke4 = -1;
    m_banke8 = -1;
    m_bankfc = -1;
    m_bank100 = -1;
    m_bank104 = -1;
    m_bank108 = -1;
    m_bankec = -1;
    m_bankf0 = -1;
    m_bankf4 = -1;
    m_bankf8 = -1;
    m_blocked = 0;
}

void CLobbySound::Remove(const char* name) {
    MonitorLock lock(m_monitor);
    PlayingMap::iterator it = m_playing.find(name);
    if (it != m_playing.end()) {
        Sound::Handle* handle = it->second.m_handle;
        handle->StopWithReleaseTime(500);
        Menu::sub_140363bf0(handle);
        m_playing.erase(it);
    }
}

void CLobbySound::RequestStop(const char* name, int releaseMs) {
    MonitorLock lock(m_monitor);
    PlayingMap::iterator it = m_playing.find(name);
    if (it != m_playing.end()) {
        it->second.m_stop = 1;
        it->second.m_stopMs = releaseMs;
    }
}

void CLobbySound::SetMuted(int muted) {
    if (m_muted != muted) {
        float volume = muted ? 0.0f : 1.0f;
        MonitorLock lock(m_monitor);
        for (PlayingMap::iterator it = m_playing.begin(); it != m_playing.end(); ++it) {
            it->second.m_handle->ApplyVolume(volume);
        }
        m_muted = muted;
    }
}

void CLobbySound::SetBlocked(int blocked) { m_blocked = blocked; }

void CLobbySound::SetUnk11c(int value) { m_unk11c = value; }

void CLobbySound::FadeIn(const char* name, int duration, int requests) {
    MonitorLock lock(m_monitor);
    PlayingMap::iterator it = m_playing.find(name);
    if (it != m_playing.end()) {
        it->second.m_handle->BeginFadeIn(duration);
    } else if (requests) {
        for (std::vector<LobbySoundRequest*>::iterator it = m_requests.begin(); it != m_requests.end(); ++it) {
            if (strcmp((*it)->m_name, name) == 0) {
                (*it)->m_fadeScale = 1.0f;
                break;
            }
        }
    }
}

void CLobbySound::FadeOut(const char* name, int duration, int requests) {
    MonitorLock lock(m_monitor);
    PlayingMap::iterator it = m_playing.find(name);
    if (it != m_playing.end()) {
        it->second.m_handle->BeginFadeOut(duration);
    } else if (requests) {
        for (std::vector<LobbySoundRequest*>::iterator it = m_requests.begin(); it != m_requests.end(); ++it) {
            if (strcmp((*it)->m_name, name) == 0) {
                (*it)->m_fadeScale = 0.0f;
                break;
            }
        }
    }
}

void CLobbySound::SetVolume(const char* name, const float& volume, int requests) {
    MonitorLock lock(m_monitor);
    PlayingMap::iterator it = m_playing.find(name);
    if (it != m_playing.end()) {
        it->second.m_handle->ApplyVolume(volume);
    } else if (requests) {
        for (std::vector<LobbySoundRequest*>::iterator it = m_requests.begin(); it != m_requests.end(); ++it) {
            if (strcmp((*it)->m_name, name) == 0) {
                (*it)->m_volume = volume;
                break;
            }
        }
    }
}

void CLobbySound::StartCross(const float& unk08, const float& unk28, const float& unk2c) {
    m_cross.m_active = 1;
    m_cross.m_unk04 = 1;
    m_cross.m_unk08 = unk08;
    m_cross.m_elapsed = 0.0f;
    m_cross.m_unk28 = unk28;
    m_cross.m_unk2c = unk2c;
}

void CLobbySound::RequestStopAll(int releaseMs) {
    MonitorLock lock(m_monitor);
    for (PlayingMap::iterator it = m_playing.begin(); it != m_playing.end(); ++it) {
        it->second.m_stop = 1;
        it->second.m_stopMs = releaseMs;
    }
}

void CLobbySound::Stop(const char* name, int releaseMs) {
    MonitorLock lock(m_monitor);
    PlayingMap::iterator it = m_playing.find(name);
    if (it != m_playing.end()) {
        Sound::Handle* handle = it->second.m_handle;
        handle->StopWithReleaseTime(releaseMs);
    }
}

void CLobbySound::Update(const float& dt, const Eva::EmVector& position, const Eva::EmVector& forward) {
    {
        MonitorLock lock(m_monitor);
        for (std::vector<LobbySoundRequest*>::iterator it = m_requests.begin(), end = m_requests.end();
             it != end;) {
            if ((*it)->m_elapsed >= (*it)->m_delay) {
                Eva::EmVector source((*it)->m_position[0], (*it)->m_position[1], (*it)->m_position[2], 0.0f);
                const Eva::EmVector* sourcePtr = (*it)->m_spatial ? &source : nullptr;
                Sound::Handle* handle = Sound::CreateHandle((*it)->m_bank, (*it)->m_keepPlaying);
                if (handle != nullptr) {
                    if ((*it)->m_spatial) {
                        handle->SetSpatialEnabled(1);
                        handle->SetSourceTransform(sourcePtr, nullptr);
                        handle->SetListenerTransform(&position, &forward);
                        handle->UpdateDistanceControl(sourcePtr, &position, (*it)->m_rangeMax);
                    }
                    if ((*it)->m_useRange) {
                        handle->SetSourceRange((*it)->m_rangeMin, (*it)->m_rangeMax);
                    }
                    handle->PlayCue((*it)->m_cue, (*it)->m_playMode, 0, 0, 0);
                    handle->ApplyVolume((*it)->m_volume);
                    handle->SetFadeScale((*it)->m_fadeScale);
                    LobbySoundPlaying playing;
                    playing.m_handle = handle;
                    playing.m_name = (*it)->m_name;
                    playing.m_position = source;
                    playing.m_rangeMax = (*it)->m_rangeMax;
                    playing.m_stop = 0;
                    playing.m_stopMs = 500;
                    playing.m_follow = (*it)->m_follow;
                    playing.m_followAxis = (*it)->m_followAxis;
                    playing.m_axisValue = (*it)->m_axisValue;
                    if (playing.m_name.empty()) {
                        char name[16];
                        sub_1402ab540(name, sizeof(name), "%ld",
                                      (static_cast<int>(m_playing.size()) << 16) | (*it)->m_cue);
                        playing.m_name = name;
                    }
                    m_playing.insert(std::make_pair(playing.m_name.c_str(), playing));
                    if (!(*it)->m_restart0c) {
                        handle->SetUnknown10(1);
                    }
                }
                if (*it != nullptr) {
                    delete *it;
                    *it = nullptr;
                }
                it = m_requests.erase(it);
                end = m_requests.end();
            } else {
                (*it)->m_elapsed += dt;
                ++it;
            }
        }
        for (PlayingMap::iterator it = m_playing.begin(); it != m_playing.end();) {
            if (it->second.m_stop) {
                if (IsRegistered(it->second.m_handle)) {
                    it->second.m_handle->StopWithReleaseTime(it->second.m_stopMs);
                    it->second.m_stop = 0;
                } else {
                    it = m_playing.erase(it);
                    continue;
                }
            }
            if (IsRegistered(it->second.m_handle)) {
                if (it->second.m_handle->IsStopped()) {
                    it->second.m_handle->StopWithReleaseTime(500);
                    Menu::sub_140363bf0(it->second.m_handle);
                    it = m_playing.erase(it);
                    continue;
                }
                if (it->second.m_follow) {
                    Eva::EmVector source = position;
                    switch (it->second.m_followAxis) {
                    case 1:
                        source.y = it->second.m_axisValue;
                        break;
                    case 2:
                        source.z = it->second.m_axisValue;
                        break;
                    case 3:
                        source.x = it->second.m_axisValue;
                        break;
                    default:
                        source = it->second.m_position;
                        break;
                    }
                    it->second.m_handle->SetSourceTransform(&source, nullptr);
                    it->second.m_handle->SetListenerTransform(&position, &forward);
                    it->second.m_handle->UpdateDistanceControl(&it->second.m_position, &position,
                                                               it->second.m_rangeMax);
                }
            } else {
                it = m_playing.erase(it);
                continue;
            }
            ++it;
        }
    }
    switch (m_duckState) {
    case 1:
        m_duckLevel -= dt * 0.5f;
        if (m_duckLevel <= 0.0f) {
            m_duckLevel = 0.0f;
            m_duckState = 0;
        }
        break;
    case 2:
        m_duckLevel += dt * 0.5f;
        if (m_duckLevel >= 1.0f) {
            m_duckLevel = 1.0f;
            m_duckState = 0;
        }
        break;
    default:
        return;
    }
    if (m_music[0] != nullptr) {
        m_music[0]->SetAisacControl(0, m_duckLevel);
    }
    if (m_music[1] != nullptr) {
        m_music[1]->SetAisacControl(0, m_duckLevel);
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
