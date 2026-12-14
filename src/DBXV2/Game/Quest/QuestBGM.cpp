#include "Game/Quest/QuestBGM.h"
#include "Game/Quest/Event/ChangeView.h"
#include "Game/Sound/Handle.h"
#include "Eva/EmMath.h"
#include "XG/Heap.h"

#include <cmath>

namespace XG {
namespace Game {
namespace Menu {
void sub_140363bf0(void* handle);  // release a sound player
// The sound player factory, playback and release (see Menu/MenuOptionHud).
void* sub_140362760(int acb, int mode);                                      // create
int sub_1403613f0(void* handle, int cue, int fade_in, int a, int b, int c);  // play
}  // namespace Menu

namespace Quest {

// GUESS: names. The quest script runner and the raid scaling flag.
struct ChangeQuestScript {
    int IsBusy();  // sub_140771dd0
};
int IsRaidBossScaled();  // sub_140818bf0
int GetPlayerCount();    // sub_140815fa0

QuestEncountBGM::QuestEncountBGM() {
}

void QuestEncountBGM::Select(float elapsed) {
    ChangeQuestSystem* quest = g_1415681b8;
    if (quest == nullptr || quest->m_map960 == nullptr) {
        return;
    }
    ChangeQuestCast* self = quest->m_map960->GetPlayerCast();
    if (self == nullptr) {
        return;
    }
    ChangeChara* player = self->GetChara();
    if (player == nullptr) {
        return;
    }

    // Find the nearest enemy and whether one is targeting the player.
    int targeted = 0;
    int alerted = 0;
    int found = 0;
    float nearest = 101.0f;
    Eva::EmVector source = Eva::EmMathConst::vZero;
    for (int i = 0; i < GetPlayerCount(); i++) {
        ChangeQuestCast* cast = nullptr;
        if (quest->m_map960 != nullptr && i >= 0 && i < GetPlayerCount()) {
            cast = quest->m_map960->GetEnemyCast(i);
        }
        if (cast == nullptr || cast->m_kind2dc != 2 || cast->IsDead()) {
            continue;
        }
        if (cast->IsAlerted()) {
            alerted = 1;
        }
        if (cast->IsHidden()) {
            continue;
        }
        ChangeChara* enemy = cast->GetChara();
        if (enemy == nullptr) {
            continue;
        }
        found = 1;
        Eva::EmVector d;
        d.v = _mm_sub_ps(player->GetPos().v, enemy->GetPos().v);
        float distance = std::sqrt(d.y * d.y + d.x * d.x + d.z * d.z);
        if (nearest > distance) {
            nearest = distance;
            source = enemy->GetPos();
            ChangeGateLink& target = enemy->m_gate1fd0;
            if (static_cast<unsigned int>(target.m_mode164) <= 1 && target.m_target050 != nullptr &&
                static_cast<ChangeChara*>(target.m_target050)->m_player44 == player->m_player44) {
                targeted = 1;
            }
        }
    }

    // During some battle phases of a scaled raid the battle music always plays.
    if ((found || alerted) && IsRaidBossScaled()) {
        ChangeBattleSystem* battle = g_1415681c0;
        if (battle != nullptr && battle->m_object4a80 != nullptr && battle->m_object4a80->m_state34 == 1) {
            ChangeAreaObject* object = battle->m_object4a80;
            if (object->m_event20 != 0) {
                nearest = 0.0f;
            } else {
                switch (object->m_mode24) {
                case 0:
                case 1:
                case 5:
                case 6:
                case 9:
                case 38:
                case 39:
                case 40:
                    break;
                default:
                    nearest = 0.0f;
                    break;
                }
            }
        }
    }

    if (m_current58 == 1) {
        Eva::EmVector listener = player->GetPos();
        UpdateDistance(&source, &listener, 100.0f);
    }
    if (TestFlag(1) && nearest < 100.0f) {
        Request(3, 500, 500);
    } else if (targeted ? nearest < 50.0f : nearest < 20.0f) {
        Request(2, 500, 500);
    } else if (nearest < 100.0f) {
        Request(1, 500, 500);
    } else {
        Request(0, 500, 500);
    }
}

QuestEventBGM::QuestEventBGM() {
}

void QuestEventBGM::Select(float elapsed) {
    if (TestFlag(8)) {
        Request(0, 500, 500);
        ClearFlag(2);
        ClearFlag(4);
        return;
    }
    if (TestFlag(2)) {
        Request(1, 500, 500);
    } else if (TestFlag(4)) {
        Request(3, 500, 500);
    } else {
        Request(2, 500, 500);
    }
}

QuestGBBBGM::QuestGBBBGM() {
}

void QuestGBBBGM::Select(float elapsed) {
    if (TestFlag(8)) {
        Request(0, 500, 500);
        ClearFlag(2);
        ClearFlag(4);
        return;
    }
    if (TestFlag(4)) {
        Request(3, 500, 500);
    } else if (TestFlag(2)) {
        Request(1, 500, 500);
    } else {
        Request(2, 500, 500);
    }
}

QuestBGM::QuestBGM()
    : m_current58(-1),
      m_next5c(-1),
      m_previous60(-1),
      m_state64(0),
      m_fadeIn68(0),
      m_flags6c(0),
      m_volume70(1.0f) {
    for (int i = 0; i < sizeof(m_slots08) / sizeof(m_slots08[0]); i++) {
        m_slots08[i].m_handle = nullptr;
        m_slots08[i].m_acb = -1;
        m_slots08[i].m_cue = -1;
    }
}

QuestBGM::~QuestBGM() {
    for (int i = 0; i < sizeof(m_slots08) / sizeof(m_slots08[0]); i++) {
        if (m_slots08[i].m_handle != nullptr) {
            Menu::sub_140363bf0(m_slots08[i].m_handle);
            m_slots08[i].m_handle = nullptr;
        }
    }
}

int QuestBGM::IsActive() {
    ChangeBattleSystem* battle = g_1415681c0;
    if (battle == nullptr) {
        return 0;
    }
    if (!(battle->m_flags24 & 0x40) && !battle->IsVersus()) {
        return 0;
    }
    ChangeQuestSystem* quest = g_1415681b8;
    if (quest != nullptr && quest->m_script908 != nullptr && quest->m_script908->IsBusy()) {
        return 0;
    }
    return 1;
}

void QuestBGM::Request(int slot, int fade_out, int fade_in) {
    if (static_cast<unsigned int>(slot) > kDirectSlot) {
        return;
    }
    if (slot != kDirectSlot) {
        if (m_current58 == slot) {
            return;
        }
        int cue = static_cast<unsigned int>(m_current58) <= kDirectSlot ? m_slots08[m_current58].m_cue : -1;
        if (cue == m_slots08[slot].m_cue) {
            return;
        }
    }
    m_next5c = slot;
    m_fadeIn68 = fade_in;
    if (m_state64 != 3) {
        FadeOutCurrent(fade_out);
        m_state64 = 3;
    }
}

void QuestBGM::PlayDirect(int cue, int fade_out, int fade_in) {
    m_slots08[kDirectSlot].m_cue = cue;
    m_next5c = kDirectSlot;
    m_fadeIn68 = fade_in;
    if (m_state64 != 3) {
        FadeOutCurrent(fade_out);
        m_state64 = 3;
    }
}

void QuestBGM::Stop() {
    if (static_cast<unsigned int>(m_current58) <= kDirectSlot) {
        Sound::Handle* handle = m_slots08[m_current58].m_handle;
        if (handle != nullptr && handle->IsStatusTwo()) {
            Menu::sub_140361d00(handle, 0);
        }
    }
    m_current58 = -1;
    m_next5c = -1;
    m_state64 = 0;
    m_fadeIn68 = 0;
    m_previous60 = -1;
    for (int i = 0; i < sizeof(m_slots08) / sizeof(m_slots08[0]); i++) {
        m_slots08[i].m_acb = 1;
    }
}

void QuestBGM::UpdateDistance(const Eva::EmVector* source, const Eva::EmVector* listener, float maximum) {
    if (static_cast<unsigned int>(m_current58) <= kDirectSlot) {
        Sound::Handle* handle = m_slots08[m_current58].m_handle;
        if (handle != nullptr && handle->IsStatusTwo()) {
            handle->UpdateDistanceControl(source, listener, maximum);
        }
    }
}

void QuestBGM::ClearFlag(unsigned int flag) {
    m_flags6c &= ~flag;
}

void QuestBGM::SetFlag(unsigned int flag) {
    m_flags6c |= flag;
}

int QuestBGM::TestFlag(unsigned int flag) {
    return (m_flags6c & flag) != 0;
}

void QuestBGM::SetFlag(unsigned int flag, int on) {
    if (on) {
        m_flags6c |= flag;
    } else {
        m_flags6c &= ~flag;
    }
}

void QuestBGM::SetVolume(float volume) {
    m_volume70 = volume;
    Sound::Handle* handle = GetHandle(m_current58);
    if (handle != nullptr) {
        handle->ApplyVolume(volume);
    }
}

void QuestBGM::SetCues(const short* cues, int acb) {
    m_slots08[0].m_cue = cues[0];
    m_slots08[1].m_cue = cues[1];
    m_slots08[2].m_cue = cues[2];
    m_slots08[3].m_cue = cues[3];
    for (int i = 0; i < sizeof(m_slots08) / sizeof(m_slots08[0]); i++) {
        Slot& slot = m_slots08[i];
        int sheet;
        if (static_cast<unsigned int>(slot.m_cue - 0xa1) <= 4) {
            sheet = 0x1ac;
        } else if (static_cast<unsigned int>(slot.m_cue - 0xa6) <= 4) {
            sheet = 0x22b;
        } else if (static_cast<unsigned int>(slot.m_cue - 0xab) <= 0x33c) {
            sheet = 0x283;
        } else {
            sheet = static_cast<unsigned int>(acb) <= 0x28a ? acb : 1;
        }
        slot.m_acb = sheet;
        slot.m_handle = static_cast<Sound::Handle*>(Menu::sub_140362760(sheet, 0));
        if (slot.m_handle != nullptr) {
            slot.m_handle->ApplyVolume(m_volume70);
        }
    }
}

void QuestBGM::FadeOut(int fade_out, int force) {
    if (force || m_state64 != 3) {
        FadeOutCurrent(fade_out);
        m_state64 = 3;
    }
}

void QuestBGM::Update(float elapsed) {
    if (!IsActive()) {
        return;
    }
    if (m_current58 != kDirectSlot && !(m_flags6c & 0x100000)) {
        Select(elapsed);
    }
    Sound::Handle* handle = nullptr;
    if (static_cast<unsigned int>(m_current58) <= kDirectSlot) {
        handle = m_slots08[m_current58].m_handle;
        if (handle == nullptr || handle->GetPlayerParameter()) {
            return;
        }
        if (handle->IsStatusTwo()) {
            m_state64 = 2;
        }
    }
    if (static_cast<unsigned int>(m_current58) <= kDirectSlot && handle != nullptr && !handle->IsStopped()) {
        return;
    }
    int next = m_next5c;
    m_state64 = 0;
    if (next < 0) {
        return;
    }
    m_previous60 = m_current58;
    m_current58 = next;
    if (static_cast<unsigned int>(next) <= kDirectSlot) {
        int fade_in = m_fadeIn68;
        int cue = m_slots08[next].m_cue;
        if (cue >= 0) {
            Sound::Handle* start = m_slots08[next].m_handle;
            if (start != nullptr && !start->GetPlayerParameter() && start->IsStopped()) {
                Menu::sub_1403613f0(start, cue, fade_in, 0, 0, 0);
            }
        }
    }
    m_next5c = -1;
    m_state64 = 1;
    m_fadeIn68 = 0;
    Sound::Handle* current = GetHandle(m_current58);
    if (current != nullptr) {
        current->ApplyVolume(m_volume70);
    }
}

void QuestBGM::Select(float elapsed) {
    // Request(0, 0, 0) without its range check.
    if (m_current58 == 0) {
        return;
    }
    int cue = static_cast<unsigned int>(m_current58) <= kDirectSlot ? m_slots08[m_current58].m_cue : -1;
    if (cue == m_slots08[0].m_cue) {
        return;
    }
    m_next5c = 0;
    m_fadeIn68 = 0;
    if (m_state64 != 3) {
        FadeOutCurrent(0);
        m_state64 = 3;
    }
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
