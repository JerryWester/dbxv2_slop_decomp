#include "Game/Quest/QuestVoice.h"

namespace XG {
namespace Game {
namespace Menu {
// The sound player factory, playback, fade and release (see QuestBGM).
void* sub_140362760(int acb, int mode);
int sub_1403613f0(void* handle, int cue, int fade_in, int a, int b, int c);
void sub_140361d00(void* handle, int fade_ms);
void sub_140363bf0(void* handle);
// GUESS: the subtitle/voice notification for a cue index or a cue name.
void sub_1403638f0(int first, int second, int third, int fourth, void* fifth, void* sixth, void* seventh,
                   float eighth, int ninth, int tenth, int eleventh);
void sub_140363af0(int first, void* second, int third, int fourth, void* fifth, void* sixth, void* seventh,
                   float eighth, int ninth, int tenth, int eleventh);
}  // namespace Menu

namespace Quest {

QuestVoice::QuestVoice() {
    for (int i = 0; i < kSlotCount; i++) {
        m_players08[i] = nullptr;
        m_extra458[i].clear();
        m_timer1148[i] = -1.0f;
        m_done1370[i] = 0;
    }
}

inline QuestVoice::~QuestVoice() {
    for (int i = 0; i < kSlotCount; i++) {
        if (m_players08[i] != nullptr) {
            Menu::sub_140361d00(m_players08[i], 500);
            Menu::sub_140363bf0(m_players08[i]);
            m_players08[i] = nullptr;
            std::vector<Sound::Handle*> extra = m_extra458[i];
            for (std::vector<Sound::Handle*>::iterator it = extra.begin(); it != extra.end(); ++it) {
                Sound::Handle* player = *it;
                if (player != nullptr) {
                    Menu::sub_140361d00(player, 500);
                    Menu::sub_140363bf0(player);
                }
            }
            m_extra458[i].clear();
        }
    }
}

void QuestVoice::AddPlayer(int sheet, int cue_sheet) {
    std::vector<Sound::Handle*>& extra = m_extra458[GetSlot(sheet)];
    Sound::Handle* player = static_cast<Sound::Handle*>(Menu::sub_140362760(cue_sheet, 0));
    extra.push_back(player);
}

int QuestVoice::QueryOwner(int sheet, void* output) {
    Sound::Handle* player = m_players08[GetSlot(sheet)];
    if (player != nullptr) {
        int result = player->QueryOwner(output);
        if (result != -1) {
            return result;
        }
    }
    return -1;
}

int QuestVoice::IsStopped(int sheet) {
    int slot = GetSlot(sheet);
    if (m_players08[slot] == nullptr) {
        return 0;
    }
    if (m_players08[slot]->GetStatus() == 4 && m_done1370[slot] != 0) {
        return 1;
    }
    int stopped = 1;
    if (!m_players08[slot]->IsStopped()) {
        stopped = 0;
    }
    std::vector<Sound::Handle*> extra = m_extra458[slot];
    for (std::vector<Sound::Handle*>::iterator it = extra.begin(); it != extra.end(); ++it) {
        Sound::Handle* player = *it;
        if (player != nullptr) {
            if (player->GetStatus() == 4 && m_done1370[slot] != 0) {
                return 1;
            }
            if (!player->IsStopped()) {
                stopped = 0;
            }
        }
    }
    return stopped;
}

int QuestVoice::Play(int sheet, int line, int notify) {
    int cue = line;  // the line within the players of this sheet
    int slot = GetSlot(sheet);
    if (m_players08[slot] == nullptr) {
        return 0;
    }
    Sound::Handle* player = nullptr;
    int count = m_players08[slot]->GetOwnerStatus();
    if (count != -1 && cue < count) {
        player = m_players08[slot];
    } else {
        if (count != -1) {
            cue -= count;
        }
        std::vector<Sound::Handle*> extra = m_extra458[slot];
        std::vector<Sound::Handle*>::iterator it = extra.begin();
        for (;;) {
            if (it == extra.end()) {
                return 0;
            }
            Sound::Handle* candidate = *it;
            if (candidate != nullptr) {
                count = candidate->GetOwnerStatus();
                if (count != -1) {
                    if (cue < count) {
                        player = candidate;
                        break;
                    }
                    cue -= count;
                }
            }
            ++it;
        }
    }
    if (player == nullptr) {
        return 0;
    }
    int id = player->GetCueId();
    if (notify) {
        Menu::sub_1403638f0(id, cue, 0, 0, nullptr, nullptr, nullptr, -1.0f, 0, 1, 0);
    }
    m_timer1148[slot] = 0;
    m_done1370[slot] = 0;
    return Menu::sub_1403613f0(player, cue, 0, 0, 0, 0);
}

int QuestVoice::PlayNamed(int sheet, void* cue, int notify) {
    int slot = GetSlot(sheet);
    if (m_players08[slot] == nullptr) {
        return 0;
    }
    Sound::Handle* player = nullptr;
    if (m_players08[slot]->QueryOwner(cue) != -1) {
        player = m_players08[slot];
    } else {
        std::vector<Sound::Handle*> extra = m_extra458[slot];
        std::vector<Sound::Handle*>::iterator it = extra.begin();
        for (;;) {
            if (it == extra.end()) {
                return 0;
            }
            Sound::Handle* candidate = *it;
            if (candidate != nullptr && candidate->QueryOwner(cue) != -1) {
                player = candidate;
                break;
            }
            ++it;
        }
    }
    if (player == nullptr) {
        return 0;
    }
    int id = player->GetCueId();
    if (notify) {
        Menu::sub_140363af0(id, cue, 0, 0, nullptr, nullptr, nullptr, -1.0f, 0, 1, 0);
    }
    m_timer1148[slot] = 0;
    m_done1370[slot] = 0;
    return player->ResolveAndPlay(cue, 0, 0, 0, 0);
}

void QuestVoice::Load(int sheet) {
    int slot = GetSlot(sheet);
    if (m_players08[slot] == nullptr) {
        m_players08[slot] = static_cast<Sound::Handle*>(Menu::sub_140362760(sheet, 0));
    }
}

void QuestVoice::Stop(int sheet) {
    int slot = GetSlot(sheet);
    if (slot < 0 || slot >= sizeof(m_players08) / sizeof(m_players08[0]) || m_players08[slot] == nullptr) {
        return;
    }
    Menu::sub_140361d00(m_players08[slot], 500);
    std::vector<Sound::Handle*> extra = m_extra458[slot];
    for (std::vector<Sound::Handle*>::iterator it = extra.begin(); it != extra.end(); ++it) {
        if (*it != nullptr) {
            Menu::sub_140361d00(*it, 500);
        }
    }
    m_timer1148[slot] = -1.0f;
    m_done1370[slot] = 0;
}

void QuestVoice::StopAll() {
    for (int sheet = 0x142; sheet < 0x17b; sheet++) {
        int slot = GetSlot(sheet);
        if (m_players08[slot] != nullptr) {
            Menu::sub_140361d00(m_players08[slot], 500);
            std::vector<Sound::Handle*> extra = m_extra458[slot];
            for (std::vector<Sound::Handle*>::iterator it = extra.begin(); it != extra.end(); ++it) {
                if (*it != nullptr) {
                    Menu::sub_140361d00(*it, 500);
                }
            }
            m_timer1148[slot] = -1.0f;
            m_done1370[slot] = 0;
        }
    }
}

void QuestVoice::Update(float elapsed) {
    for (int i = 0; i < kSlotCount; i++) {
        if (m_timer1148[i] >= 0.0f && m_done1370[i] != 1) {
            m_timer1148[i] += elapsed;
            if (m_timer1148[i] > 3.0f) {
                m_done1370[i] = 1;
            }
        }
    }
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
