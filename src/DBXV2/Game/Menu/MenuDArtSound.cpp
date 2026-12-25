#include "Game/Menu/MenuDArtSound.h"

#include <algorithm>
#include <string>

#include "Game/Sound/Handle.h"
#include "Game/Sound/System.h"
#include "XG/TimeBase.h"

// The game calls it where the vectors are cleared.
extern template void std::vector<XG::Game::Menu::DArtSoundListPart*>::_Tidy();  // sub_140070770

namespace XG {
namespace Game {
namespace Menu {

extern Sound::System* g_1415681f0;
extern "C" __int64 sub_140994410(int playback);  // GUESS: the time of a playback in ms, middleware

namespace {

enum { BANK_BGM_1A6 = 0x1a6, BANK_BGM_1A9 = 0x1a9, BANK_BGM_287 = 0x287 };

// The sound bank for every kind of track. GUESS: the number of entries.
int s_banks[] = {1, BANK_BGM_1A9, 0x1ac, 0x22b, 0x283, BANK_BGM_287, BANK_BGM_1A6, 0x1a0, 0x1a1, -1, 0x19f, -1};

}  // namespace

MenuDArtSound::MenuDArtSound() {
    m_banks_loaded = 0;
    m_ready = 0;
    m_handles[0] = nullptr;
    m_handles[1] = nullptr;
    m_next = 0;
    m_track = nullptr;
    m_last_track = nullptr;
    m_default = 0;
    m_playing = 0;
    m_is_list = 0;
    m_index = 0;
    m_time = 0.0f;
    m_length = 0.0f;
    const unsigned int seed = static_cast<unsigned int>(GetTimeBaseCount());
    m_random.SetSeed(seed);
}

inline MenuDArtSound::~MenuDArtSound() {
    Release();
}

void MenuDArtSound::LoadBanks() {
    if (!m_banks_loaded) {
        g_1415681f0->RequestBank(BANK_BGM_1A9, "BGM/CAR_TU6_Add_BGM", 1);
        g_1415681f0->RequestBank(BANK_BGM_287, "BGM/CAR_TU21_BGM", 1);
        g_1415681f0->RequestBank(BANK_BGM_1A6, "BGM/TTL_BGM", 1);
        m_banks_loaded = 1;
    }
}

inline const MenuDArtSound::List* MenuDArtSound::FindList(int id) const {
    const List* list = nullptr;
    for (int i = 0; i < m_lists.size(); ++i) {
        if (m_lists[i].id == id) {
            list = &m_lists[i];
            break;
        }
    }
    return list;
}

inline DArtSoundTrackView* MenuDArtSound::FindTrack(int id) const {
    const auto it = std::find_if(m_tracks.begin(), m_tracks.end(),
                                 [id](const DArtSoundTrackView* track) { return track->id == id; });
    return it != m_tracks.end() ? *it : nullptr;
}

// A list is played in random order.
void MenuDArtSound::Play(int index) {
    DArtSoundTrackView* track = m_tracks[index];
    int is_list;
    if (track->kind == DArtSoundTrackView::KIND_LIST) {
        const int id = track->value;
        m_playlist.clear();
        const List* list = FindList(id);
        if (list == nullptr) {
            m_playlist.resize(1);
            m_playlist[0].track = m_tracks[0];
            m_playlist[0].seconds = 0;
            PlayNext();
        } else {
            m_playlist.resize(list->parts.size());
            auto entry = m_playlist.begin();
            for (auto it = list->parts.begin(); it != list->parts.end(); ++it) {
                entry->track = FindTrack((*it)->track);
                entry->seconds = (*it)->seconds;
                ++entry;
            }
            Shuffle();
            PlayNext();
        }
        is_list = 1;
    } else if (track->kind == DArtSoundTrackView::KIND_STOP) {
        sub_1404dbd50(500);
        return;
    } else {
        Change(s_banks[track->kind], track->value, 0, 500, 0);
        m_last_track = m_track;
        m_track = track;
        is_list = 0;
    }
    m_is_list = is_list;
    m_time = 0.0f;
    m_playing = 1;
}

void MenuDArtSound::sub_1404dbbf0() {
    Play(m_default);
}

void MenuDArtSound::Release() {
    m_next = 0;
    m_track = nullptr;
    m_last_track = nullptr;
    m_playing = 0;
    m_is_list = 0;
    m_index = 0;
    if (m_handles[0] != nullptr) {
        m_handles[0]->StopWithReleaseTime(0);
        sub_140363bf0(m_handles[0]);
        m_handles[0] = nullptr;
    }
    if (m_handles[1] != nullptr) {
        m_handles[1]->StopWithReleaseTime(0);
        sub_140363bf0(m_handles[1]);
        m_handles[1] = nullptr;
    }
    if (m_banks_loaded) {
        Sound::System* system = g_1415681f0;
        Sound::StopBankType(-1, 0);
        Sound::StopAndCollectHandles();
        system->ReleaseBank(BANK_BGM_1A9);
        system->ReleaseBank(BANK_BGM_287);
        system->ReleaseBank(BANK_BGM_1A6);
        m_tracks.clear();
        m_lists.clear();
        m_playlist.clear();
        m_banks_loaded = 0;
        m_ready = 0;
    }
}

void MenuDArtSound::sub_1404dbd50(int milliseconds) {
    if (Sound::Handle* handle = GetHandle()) {
        handle->StopWithReleaseTime(milliseconds);
    }
    m_playing = 0;
    m_is_list = 0;
    m_index = 0;
}

void MenuDArtSound::Update(float delta) {
    if (!m_ready || !m_playing) {
        return;
    }
    m_time += delta;
    if (!m_is_list || m_track == nullptr) {
        return;
    }
    float time = m_time;
    if (m_length < -1.0f) {
        Sound::Handle* handle = GetCurrent();
        if (handle != nullptr) {
            const int playback = handle->GetPlaybackId();
            if (playback >= 0) {
                time = sub_140994410(playback) * 0.001f;
            }
        }
    }
    if (m_length > 0.0f && m_length <= m_time) {
        if (Sound::Handle* handle = GetHandle()) {
            handle->StopWithReleaseTime(10000);
        }
        m_length = 0.0f;
    } else if (m_length < -1.0f && time >= -m_length) {
        if (Sound::Handle* handle = GetHandle()) {
            handle->StopWithReleaseTime(0);
        }
        m_length = 0.0f;
    }
    Sound::Handle* handle = GetHandle();
    if (handle == nullptr || handle->IsStopped()) {
        ++m_index;
        if (m_index >= m_playlist.size()) {
            Shuffle();
        }
        PlayNext();
        m_time = 0.0f;
    }
}

void MenuDArtSound::Change(int bank, int cue, int player_mode, int release_ms, int) {
    Sound::Handle*& old = GetCurrent();
    Sound::Handle*& handle = GetNext();
    if (old != nullptr) {
        old->StopWithReleaseTime(release_ms);
        Sound::RetireHandle(old, release_ms);
        old = nullptr;
    }
    handle = Sound::CreateHandle(bank, 0);
    if (handle != nullptr) {
        if (player_mode) {
            handle->SetPlayerMode(0);
        }
        handle->PlayCue(cue, 0, 0, 0, 0);
    }
    m_next ^= 1;
}

void MenuDArtSound::PlayNext() {
    DArtSoundTrackView* track = m_playlist[m_index].track;
    const float seconds = static_cast<float>(m_playlist[m_index].seconds);
    int player_mode = 1;
    if (seconds > 0.0f) {
        player_mode = 0;
    }
    Change(s_banks[track->kind], track->value, player_mode, 1000, 0);
    m_length = static_cast<float>(m_playlist[m_index].seconds);
    m_last_track = m_track;
    m_track = track;
}

// Tries up to ten times not to start with the track that was played before.
void MenuDArtSound::Shuffle() {
    if (m_playlist.size() > 1) {
        const auto random = [random_source = &m_random](std::size_t count) {
            return static_cast<unsigned int>(random_source->GetFlt() * static_cast<unsigned int>(count));
        };
        int tries = 0;
        bool is_repeated;
        do {
            std::random_shuffle(m_playlist.begin(), m_playlist.end(), random);
            is_repeated = m_playlist.at(0).track == m_last_track;
            if (is_repeated) {
                ++tries;
            }
        } while (tries < 10 && is_repeated);
        m_index = 0;
    }
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
