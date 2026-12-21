#include "XG/Heap.h"
#include "Game/Common/CSoundPlay.h"
#include "Game/Sound/Handle.h"
#include "Game/Sound/System.h"
#include "XG/DateTime.h"
#include <algorithm>

namespace XG { namespace Game { namespace Sound {
// Existing factory definition/true return type in Sound/System; declaration only.
Handle* CreateHandle(int cue, int keep_playing);
}}}

namespace XG { namespace Game { namespace Common {
extern const int dat_140fa73f0[11];
extern const int dat_140fa7420[11];
extern const int dat_140fa7450[11];
extern const int dat_140fa7480[11];

namespace {
struct PlaylistRandom {
    Eva::EmRandom& random;
    unsigned int operator()(unsigned int count) const {
        return static_cast<unsigned int>(random.GetFlt() * count);
    }
};
}


CSoundPlay::CSoundPlay()
    : m_handle(nullptr), m_state(0), m_index(-1), m_current{-1, -1},
      m_list(0), m_mode(0), m_last_playback(-1) {
    DateTime date;
    _FILETIME time;
    GetTickTimeLocal(time);
    ConvertDateTime(time, date);
    m_random.SetSeed((date.millisecond << 16) | date.second);
}

inline CSoundPlay::~CSoundPlay() {
    if (m_handle != nullptr) {
        m_handle->SetPlayerMode(-1);
        Menu::sub_140363bf0(m_handle);
        m_handle = nullptr;
    }
    m_state = 0;
}

void CSoundPlay::Stop() {
    if (m_handle != nullptr) {
        m_handle->SetPlayerMode(-1);
        Menu::sub_140363bf0(m_handle);
        m_handle = nullptr;
    }
    m_state = 0;
}

void CSoundPlay::ApplyVolume(float volume) {
    if (m_handle != nullptr) m_handle->ApplyVolume(volume);
}

void CSoundPlay::FadeOut(int release_ms) {
    FadeOutImpl(release_ms);
}

// GUESS reconstruction helper for the native inlined fade boundary (C646).
// The ordinary public entry above retains its out-of-line ABI without forcing
// emission of the helper or using compiler-specific inline controls.
inline void CSoundPlay::FadeOutImpl(int release_ms) {
    if (m_handle != nullptr) m_handle->StopWithReleaseTime(release_ms);
    m_entries.clear();
    m_current.bank = -1;
    m_current.cue = -1;
    m_list = 0;
    m_mode = 0;
    m_state = 2;
    m_index = -1;
    m_last_playback = -1;
}

int CSoundPlay::Play(int list, int mode) {
    if (m_list == list && m_mode == mode && m_handle != nullptr &&
        m_handle->IsStatusTwo() != 0) return 0;

    Entry previous = m_current;
    FadeOutImpl(500);
    m_current = previous;

    int second_bank = mode == 3;
    if (mode == 5) second_bank = 1;
    else if (mode != 2) goto second_bank_entries;
    {
        if (list == 0) {
            for (int i = 0; i < sizeof(dat_140fa73f0) / sizeof(dat_140fa73f0[0]); ++i) {
                Entry entry = {0x1a0, dat_140fa73f0[i]};
                m_entries.push_back(entry);
            }
        } else if (list == 1) {
            for (int i = 0; i < sizeof(dat_140fa7420) / sizeof(dat_140fa7420[0]); ++i) {
                Entry entry = {0x1a0, dat_140fa7420[i]};
                m_entries.push_back(entry);
            }
        }
    }
second_bank_entries:
    if (second_bank) {
        if (list == 0) {
            for (int i = 0; i < sizeof(dat_140fa7450) / sizeof(dat_140fa7450[0]); ++i) {
                Entry entry = {0x1a1, dat_140fa7450[i]};
                m_entries.push_back(entry);
            }
        } else if (list == 1) {
            for (int i = 0; i < sizeof(dat_140fa7480) / sizeof(dat_140fa7480[0]); ++i) {
                Entry entry = {0x1a1, dat_140fa7480[i]};
                m_entries.push_back(entry);
            }
        }
    }
    if (m_entries.size() == 0) return 0;

    int rounds = 0;
    int same;
    int different;
    do {
        std::random_shuffle(m_entries.begin(), m_entries.end(), PlaylistRandom{m_random});
        Entry first = m_entries.at(0);
        same = first.bank == m_current.bank && first.cue == m_current.cue;
        different = first.bank != m_current.bank || first.cue != m_current.cue;
        if (same) ++rounds;
    } while (rounds < 10 && !different);

    if (m_handle != nullptr) {
        m_handle->SetPlayerMode(-1);
        Menu::sub_140363bf0(m_handle);
        m_handle = nullptr;
    }
    m_index = 0;
    Entry entry = m_entries.at(0);
    m_handle = Sound::CreateHandle(entry.bank, 0);
    if (m_handle != nullptr) {
        m_handle->SetPlayerMode(0);
        m_handle->PlayCue(entry.cue, 0, 0, 0, 0);
        m_current = entry;
        m_last_playback = -1;
    }
    m_list = list;
    m_mode = mode;
    m_state = 1;
    return 1;
}

void CSoundPlay::Update() {
    switch (m_state) {
    case 1:
        if (m_handle != nullptr && m_handle->IsStopped() != 0) {
            ++m_index;
            if (m_index >= m_entries.size()) {
                Play(m_list, m_mode);
                return;
            }
            m_handle->SetPlayerMode(-1);
            Menu::sub_140363bf0(m_handle);
            Entry entry = m_entries.at(m_index);
            m_handle = Sound::CreateHandle(entry.bank, 0);
            if (m_handle != nullptr) {
                m_handle->SetPlayerMode(0);
                m_handle->PlayCue(entry.cue, 0, 0, 0, 0);
                m_current = entry;
                m_last_playback = -1;
            }
        } else if (m_handle != nullptr) {
            // The shared Handle contract was corrected to a 64-bit playback
            // value in #1505; preserve its full width for wraparound detection.
            std::int64_t playback = m_handle->GetPlaybackValue();
            if (playback < m_last_playback) {
                m_handle->StopWithReleaseTime(0);
                playback = -1;
            }
            m_last_playback = playback;
        }
        break;
    case 2:
        if (m_handle != nullptr && m_handle->IsStopped() != 0) {
            m_handle->SetPlayerMode(-1);
            Menu::sub_140363bf0(m_handle);
            m_handle = nullptr;
        }
        if (m_handle == nullptr) m_state = 0;
        break;
    }
}

}}}
