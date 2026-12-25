#include "XG/Heap.h"
#include "Game/Demo/SoundPlayer.h"

#include "Game/Battle/CharacterFileHandle.h"
#include "Game/Common/FileSystemAccess.h"
#include "Game/Sound/Handle.h"
#include "Game/Sound/System.h"

namespace XG {
namespace Game {
extern Sound::System* g_1415681f0;

namespace Sound {
Handle* CreateHandle(int cue, int keep_playing);  // 0x140362760
}

namespace Demo {

// Views of the system and the player, for the time of the cutscene.
struct SoundClock {
    unsigned char m_unknown00[0x14];
    float m_frame;
};
struct SoundOwner {
    SoundClock* GetClock() const { return m_clock; }

    unsigned char m_unknown00[0x80];
    SoundClock* m_clock;
};
struct SoundService {
    SoundClock* GetClock() const { return m_owner ? m_owner->GetClock() : nullptr; }

    unsigned char m_unknown00[0x18];
    SoundOwner* m_owner;
};
extern SoundService* g_1415681e0;

namespace {

const int s_banks[SoundPlayer::NUM_TYPES] = {33, 34, 35};              // 0x141496db0
const unsigned int s_num_handles[SoundPlayer::NUM_TYPES] = {16, 4, 1};  // 0x141496dc0

inline float Round(float value) {
    return static_cast<float>(static_cast<int>(value >= 0.0f ? value + 0.5f : value - 0.49999994f));
}

}  // namespace

SoundPlayer::SoundPlayer() : m_file(nullptr), m_next(0) {
    m_prepared[0] = -1;
    m_prepared[1] = -1;
    m_prepared[2] = -1;
}

SoundPlayer::~SoundPlayer() {
    Release();
}

inline const SoundEventFile::Event* SoundEventFile::GetEvents() const {
    if (num <= 0) return nullptr;
    if (offset < sizeof(SoundEventFile)) return nullptr;
    return reinterpret_cast<const Event*>(reinterpret_cast<const char*>(this) + offset);
}

int SoundPlayer::IsLoaded() const {
    if (m_file && !m_file->IsLoaded()) return 0;
    return g_1415681f0->ArePendingBanksEmpty();
}

// GUESS: a body of its own, because the game has IsPrepared as a function and expands it in Play.
__forceinline int SoundPlayer::CheckPrepared(int type) {
    auto found = m_handles.find(type);
    if (found != m_handles.end()) {
        for (auto it = found->second.begin(), end = found->second.end(); it != end; ++it) {
            Sound::Handle* handle = *it;
            if (handle && !handle->IsPastStatusOne()) return 0;
        }
    }
    return 1;
}

int SoundPlayer::IsPrepared(int type) {
    if (static_cast<unsigned int>(type) < NUM_TYPES && CheckPrepared(type)) return 1;
    return 0;
}

void SoundPlayer::SetPaused(int type, int paused, int fade_ms) {
    if (static_cast<unsigned int>(type) >= NUM_TYPES) return;
    auto found = m_handles.find(type);
    if (found != m_handles.end()) {
        for (auto it = found->second.begin(), end = found->second.end(); it != end; ++it) {
            Sound::Handle*& handle = *it;
            if (handle) handle->SetPaused(paused, fade_ms);
        }
    }
}

// GUESS: likewise, expanded in Update.
__forceinline void SoundPlayer::PlayHandle(int type, int cue) {
    if (static_cast<unsigned int>(type) >= NUM_TYPES) return;
    Sound::Handle*& handle = FindHandle(type, m_prepared[type]);
    if (!handle) return;
    if (m_prepared[type] >= 0 && CheckPrepared(type)) {
        SetPaused(type, 0, 0);
        m_prepared[type] = -1;
    } else {
        handle->PlayCue(cue, 0, 0, 0, 0);
    }
}

void SoundPlayer::Play(int type, int cue) {
    PlayHandle(type, cue);
}

void SoundPlayer::Release() {
    for (int i = 0; i < NUM_TYPES; ++i) {
        auto found = m_handles.find(i);
        if (found != m_handles.end()) {
            for (auto it = found->second.begin(), end = found->second.end(); it != end; ++it) {
                Sound::Handle*& handle = *it;
                if (handle) {
                    handle->StopWithReleaseTime(500);
                    Menu::sub_140363bf0(handle);
                    handle = nullptr;
                }
            }
            HandleList& handles = found->second;
            handles.clear();
            g_1415681f0->ReleaseBank(s_banks[i]);
            m_prepared[i] = -1;
        }
    }
    Common::ReleaseFile(m_file);
    m_file = nullptr;
}

void SoundPlayer::StopAll() {
    for (int i = 0; i < NUM_TYPES; ++i) {
        auto found = m_handles.find(i);
        if (found == m_handles.end()) continue;
        for (auto it = found->second.begin(), end = found->second.end(); it != end; ++it) {
            Sound::Handle*& handle = *it;
            if (handle) handle->StopWithReleaseTime(0);
        }
        m_prepared[i] = -1;
    }
    m_next = 0;
}

void SoundPlayer::CreateHandles() {
    for (int i = 0; i < NUM_TYPES; ++i) {
        if (m_handles.find(i) != m_handles.end()) continue;
        HandleList handles;
        handles.reserve(s_num_handles[i]);
        for (unsigned int j = 0; j < s_num_handles[i]; ++j) {
            handles.push_back(Sound::CreateHandle(s_banks[i], 0));
        }
        m_handles.insert(HandleMap::value_type(i, handles));
    }
}

void SoundPlayer::Stop(int type, int release_ms) {
    if (static_cast<unsigned int>(type) >= NUM_TYPES) return;
    auto found = m_handles.find(type);
    if (found != m_handles.end()) {
        for (auto it = found->second.begin(), end = found->second.end(); it != end; ++it) {
            Sound::Handle*& handle = *it;
            if (handle) handle->StopWithReleaseTime(release_ms);
        }
    }
}

void SoundPlayer::Update(float delta) {
    if (delta <= 0.0f || !m_file) return;
    const SoundEventFile* file = static_cast<const SoundEventFile*>(m_file->GetData());
    if (!file || file->num <= 0) return;
    const SoundClock* clock = g_1415681e0->GetClock();
    if (!clock || m_next >= file->num) return;
    const int frame = static_cast<int>(Round(clock->m_frame));
    const SoundEventFile::Event* event = &file->GetEvents()[m_next];
    while (event->frame <= frame) {
        // Leaves out what is late by more than five frames.
        if (frame - event->frame <= 5 && event->cue >= 0) PlayHandle(0, event->cue);
        ++m_next;
        if (m_next >= file->num) break;
        event = &file->GetEvents()[m_next];
    }
}

Sound::Handle*& SoundPlayer::FindHandle(int type, int cue) {
    auto found = m_handles.find(type);
    if (found != m_handles.end()) {
        for (auto it = found->second.begin(), end = found->second.end(); it != end; ++it) {
            Sound::Handle*& handle = *it;
            if (!handle) continue;
            if (cue != -1) {
                if (cue == handle->GetPlaybackLow()) return handle;
            } else if (handle->IsStopped()) {
                handle->StopWithReleaseTime(0);
                return handle;
            } else if (!handle->IsStatusTwo() && handle->IsPastStatusOne()) {
                return handle;
            }
        }
    }
    static Sound::Handle* s_none;  // 0x141587c70
    s_none = nullptr;
    return s_none;
}

}  // namespace Demo
}  // namespace Game
}  // namespace XG
