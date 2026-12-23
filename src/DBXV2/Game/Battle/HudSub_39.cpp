#include "Game/Battle/HudSub_39.h"
#include "Game/Battle/Core/MainSystem.h"
#include "Game/Sound/Handle.h"
#include "Game/Sound/System.h"
#include "XG/Heap.h"
#include <list>
#include <vector>

// The target keeps these members of the containers as functions of their own.
typedef XG::Game::Battle::HudSub_39::Request HudSub_39Request;
typedef std::pair<const int, HudSub_39Request> HudSub_39Pair;
extern template std::deque<HudSub_39Request>::~deque();
extern template std::list<HudSub_39Pair>::~list();
extern template std::vector<std::list<HudSub_39Pair>::_Unchecked_iterator>::~vector();
extern template HudSub_39Request& std::unordered_map<int, HudSub_39Request>::operator[](const int&);

namespace XG { namespace Game { namespace Battle {

// GUESS: view of the object that knows the bank of the current battle.
struct HudSub_39Sounds {
    unsigned char m_unknown00[0x18];
    int m_bank18;
};
extern HudSub_39Sounds* g_14157fa70;
extern Core::MainSystem* g_1415681c0;

// Two settings, not reviewed. The second one selects the scale of the volume.
int sub_140859510();
unsigned int sub_140857200();

const float HudSub_39::kScales[6] = {0.0f, 0.2f, 0.4f, 0.6f, 0.8f, 1.0f};

inline void HudSub_39::Stop() {
    if (m_player00->m_handle00 != nullptr) {
        m_player00->m_handle00->StopWithReleaseTime(0);
        Menu::sub_140363bf0(m_player00->m_handle00);
        m_player00->m_handle00 = nullptr;
    }
}

inline HudSub_39::Player::Player()
    : m_handle00(nullptr), m_unknown08(0), m_unknown0c(0), m_maxWait10(180.0f), m_minPause14(5.0f), m_clock18(0.0f) {}

inline HudSub_39::Player::~Player() {
    if (m_handle00 != nullptr) {
        m_handle00->StopWithReleaseTime(500);
        Menu::sub_140363bf0(m_handle00);
    }
}

HudSub_39::HudSub_39()
    : m_bank70(-1),
      m_volume74(1.0f),
      m_scale78(0.0f),
      m_applied7c(0.0f),
      m_scale80(1.0f),
      m_enabled84(0),
      m_pause88(0.0f) {
    m_enabled84 = sub_140859510();
    m_scale78 = kScales[sub_140857200()];
    m_player00 = std::unique_ptr<Player>(new Player);
}

HudSub_39::~HudSub_39() {
    Stop();
}

void HudSub_39::Push(int cue, int kind) {
    if (!m_enabled84) return;
    m_queue08.emplace_back(cue, kind, m_player00->m_clock18);
}

void HudSub_39::ApplyVolume() {
    if (!m_enabled84) return;
    const float volume = m_scale78 * m_volume74 * m_scale80;
    if (volume != m_applied7c && m_player00->m_handle00 != nullptr) {
        m_player00->m_handle00->ApplyVolume(volume);
        m_applied7c = volume;
    }
}

void HudSub_39::Reset() {
    Stop();
    m_bank70 = g_14157fa70->m_bank18;
}

// Drops what repeats the last sound of its kind too early or waited too long.
void HudSub_39::Skip() {
    do {
        const Request request = m_queue08.front();
        if (m_last30.find(request.kind) != m_last30.end()) {
            const Request& last = m_last30[request.kind];
            if (request.time - last.time < m_player00->m_minPause14 && request.cue == last.cue) {
                m_queue08.pop_front();
                continue;
            }
        }
        const Request next = m_queue08.front();
        if (m_player00->m_clock18 - next.time <= m_player00->m_maxWait10) break;
        m_queue08.pop_front();
    } while (!m_queue08.empty());
}

void HudSub_39::ApplyVolumeUnscaled() {
    if (!m_enabled84) return;
    const float volume = m_scale78 * m_volume74;
    if (volume != m_applied7c && m_player00->m_handle00 != nullptr) {
        m_player00->m_handle00->ApplyVolume(volume);
        m_applied7c = volume;
    }
}

inline void HudSub_39::Play(int cue) {
    if (!m_enabled84) return;
    if (m_player00->m_handle00 == nullptr && m_bank70 != -1) {
        m_player00->m_handle00 = Sound::CreateHandle(m_bank70, 1);
    }
    if (m_player00->m_handle00 == nullptr) return;
    const int first = g_1415681c0->GetMode() == 1 ? 110 : 157;
    m_player00->m_handle00->PlayCue(first + cue, 0, 0, 0, 0);
}

void HudSub_39::Update(const float& elapsed) {
    if (!m_enabled84) return;
    m_player00->m_clock18 += elapsed;
    if (m_queue08.empty()) return;
    if (m_player00->m_handle00 != nullptr && m_player00->m_handle00->IsStatusTwo() == 1) return;
    Skip();
    if (m_queue08.empty()) return;
    if (m_pause88 < 0.1f) {
        m_pause88 += elapsed;
        return;
    }
    const Request& front = m_queue08.front();
    const Request request = front;
    if (m_last30.find(request.kind) == m_last30.end()) {
        m_last30.emplace(request.kind, request);
    } else {
        m_last30[request.kind] = front;
    }
    Play(m_queue08.front().cue);
    m_queue08.pop_front();
    m_pause88 = 0.0f;
}
}}}  // namespace XG::Game::Battle
