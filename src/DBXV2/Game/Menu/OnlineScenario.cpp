#include "XG/Heap.h"
#include "Game/Menu/OnlineScenario.h"
#include "Game/Menu/CmnMenuFade.h"
#include "Game/Menu/CQuestSort.h"
#include "Game/Menu/FesReceptionState.h"
#include <cstring>

namespace XG { namespace Game {
namespace Common {
void ReleaseFile(Battle::CharacterFileHandle* file);  // 0x1402dca50
}
namespace Menu {
// GUESS: name. The part of an entry of the quest tables that is read here.
struct QuestSortEntryNumber {
    unsigned char unknown00[0x0c];
    int number;
};

static inline int GetNumber(const QuestSortEntry* entry) {
    return reinterpret_cast<const QuestSortEntryNumber*>(entry)->number;
}

OnlineScenario::OnlineScenario(int quest) : OggyBase(0, 0) {
    m_quest230 = quest;
    m_is_open234 = 1;
    m_is_loading238 = 0;
    m_is_loaded23c = 0;
    m_decision240 = DECISION_NONE;
    m_is_resumed244 = 0;
    m_is_ended248 = 0;
    m_textures250 = nullptr;
    m_fade258 = nullptr;
    m_is_faded260 = 0;
    m_menu268 = nullptr;
    std::memset(m_files47e8, 0, sizeof(m_files47e8));
    m_sound47f0 = nullptr;
    SetState(&OnlineScenario::StateWait);
}

OnlineScenario::OnlineScenario() : OggyBase(0, 0) {
    m_quest230 = -1;
    m_is_open234 = 0;
    m_is_loading238 = 0;
    m_is_loaded23c = 0;
    m_decision240 = DECISION_NONE;
    m_is_resumed244 = 0;
    m_is_ended248 = 0;
    m_textures250 = nullptr;
    m_fade258 = nullptr;
    m_is_faded260 = 0;
    m_menu268 = nullptr;
    std::memset(m_files47e8, 0, sizeof(m_files47e8));
    m_sound47f0 = nullptr;
    SetState(&OnlineScenario::StateWait);
}

inline OnlineScenario::~OnlineScenario() {
    OnlineScenario::vf12();
}

int OnlineScenario::GetQuestIndex(int number) {
    QuestSort* sort = CQuestSort::Get();
    for (unsigned int i = 0; i < sort->GetOsqNum(); ++i) {
        if (GetNumber(sort->GetOsq(i)) == number) {
            return i;
        }
    }
    return 0;
}

void OnlineScenario::vf11(Eva::EmDrawContext* ctx) {
    m_archive2c70.Draw(ctx);
    if (m_fade258 != nullptr) {
        m_fade258->vf11(ctx);
    }
    m_detail15a0.Draw(ctx);
    if (m_menu268 != nullptr) {
        m_menu268->vf11(ctx);
    }
}

void OnlineScenario::vf12() {
    SetMenuFlagMask(1, 1);
    Release();
    SetState(nullptr);
}

void OnlineScenario::Request(int quest) {
    m_quest230 = quest;
    m_is_open234 = 1;
    SetMenuFlagMask(1, 0);
    Release();
    m_is_loading238 = 1;
    m_is_loaded23c = 0;
    SetState(&OnlineScenario::sub_140630af0);
}

void OnlineScenario::Request() {
    m_quest230 = -1;
    m_is_open234 = 0;
    SetMenuFlagMask(1, 0);
    Release();
    m_is_loading238 = 1;
    m_is_loaded23c = 0;
    SetState(&OnlineScenario::sub_140630af0);
}

void OnlineScenario::Release() {
    m_reward47b0.sub_14063a6c0();
    m_archive2c70.Unload();
    m_detail15a0.Unload();
    m_scripts47d0.Release();
    if (m_menu268 != nullptr) {
        delete m_menu268;
        m_menu268 = nullptr;
    }
    m_is_faded260 = 0;
    if (m_fade258 != nullptr) {
        delete m_fade258;
        m_fade258 = nullptr;
    }
    if (m_textures250 != nullptr) {
        delete m_textures250;
        m_textures250 = nullptr;
    }
    for (int i = 0; i < kFileCount; ++i) {
        if (m_files47e8[i] != nullptr) {
            Common::ReleaseFile(m_files47e8[i]);
            m_files47e8[i] = nullptr;
        }
    }
    m_is_loading238 = 0;
    m_is_loaded23c = 0;
    SetState(nullptr);
}

int OnlineScenario::IsClosed() {
    return IsSuspended() ? 1 : 0;
}

void OnlineScenario::Func630420() {
    m_decision240 = DECISION_NONE;
    m_is_resumed244 = 0;
    m_is_ended248 = 1;
}

void OnlineScenario::Func630440() {
    m_decision240 = DECISION_NONE;
    m_is_resumed244 = 1;
    m_is_ended248 = 0;
}

void OnlineScenario::StateChoose() {
    if (m_quest230 < 0) {
        if (m_archive2c70.IsChosen()) {
            if (m_archive2c70.GetChoice() == 0) {
                m_decision240 = DECISION_MENU;
                m_quest230 = -1;
                m_is_resumed244 = 0;
                m_is_ended248 = 0;
                SetState(&OnlineScenario::StateWaitAnswer);
            } else if (m_archive2c70.GetChoice() == 1) {
                const unsigned int chapter = m_archive2c70.GetChapter();
                QuestSort* sort = CQuestSort::Get();
                m_quest230 = chapter < sort->GetOsqNum() ? GetNumber(sort->GetOsq(chapter)) : 1;
                SetState(&OnlineScenario::StateDetail);
            } else {
                m_archive2c70.Resume();
            }
        }
    }
    if (m_archive2c70.IsHidden()) {
        SetMenuFlagMask(4, m_quest230 >= 0);
        SetState(&OnlineScenario::StateClose);
    }
}

void OnlineScenario::StateDetail() {
    if (GetPrevCount() == 0) {
        m_detail15a0.Open(m_param270, GetQuestIndex(m_quest230), 0.0f, 1);
    }
    if (m_detail15a0.IsHidden()) {
        if (m_detail15a0.IsDecided()) {
            m_decision240 = DECISION_START;
            m_is_resumed244 = 0;
            m_is_ended248 = 0;
            SetState(&OnlineScenario::StateWaitAnswer);
        } else {
            m_archive2c70.Resume();
            m_quest230 = -1;
            SetState(&OnlineScenario::StateChoose);
        }
    }
}

void OnlineScenario::StateWaitAnswer() {
    if (GetPrevCount() == 0 && !m_is_faded260) {
        m_fade258->Start();
        m_is_faded260 = 1;
    }
    if (m_is_ended248) {
        m_archive2c70.Cancel();
    } else if (m_is_resumed244) {
        m_archive2c70.Resume();
        m_quest230 = -1;
    } else {
        return;
    }
    m_decision240 = DECISION_NONE;
    m_is_resumed244 = 0;
    m_is_ended248 = 0;
    if (m_is_faded260) {
        m_fade258->Hide();
        m_is_faded260 = 0;
    }
    SetState(&OnlineScenario::StateChoose);
}

void OnlineScenario::StateSingleDetail() {
    if (GetPrevCount() == 0) {
        m_detail15a0.Open(m_param270, GetQuestIndex(m_quest230), -44.0f, 0);
    }
    if (m_detail15a0.IsHidden()) {
        if (m_detail15a0.IsDecided()) {
            SetMenuFlagMask(4, 1);
        } else {
            SetMenuFlagMask(4, 0);
        }
        SetState(&OnlineScenario::StateClose);
    }
}

void OnlineScenario::StateClose() {
    SetMenuFlagMask(1, 1);
    SetState(nullptr);
}

void OnlineScenario::StateWait() {
    if (m_is_open234) {
        if (m_is_loaded23c) {
            Open(m_quest230);
        } else {
            Request(m_quest230);
        }
    }
}

void OnlineScenario::StateEndArchive() {
    if (m_archive2c70.IsChosen()) {
        if (!m_is_faded260) {
            m_fade258->Start();
            m_is_faded260 = 1;
        }
        SetState(&OnlineScenario::sub_140630fb0);
    } else if (m_archive2c70.IsHidden()) {
        SetMenuFlagMask(4, 0);
        SetState(&OnlineScenario::StateClose);
    }
}

void OnlineScenario::SetSound(OsqSound* sound) {
    m_sound47f0 = sound;
}

void OnlineScenario::Open(int quest) {
    m_quest230 = quest;
    SetMenuFlagMask(1, 0);
    SetMenuFlagMask(4, 0);
    m_decision240 = DECISION_NONE;
    m_is_resumed244 = 0;
    m_is_ended248 = 0;
    if (m_is_loading238) {
        m_is_open234 = 1;
    } else if (m_is_loaded23c) {
        m_is_open234 = 0;
        SetState(&OnlineScenario::sub_140630ef0);
    } else {
        Request(m_quest230);
    }
}
}}}  // namespace XG::Game::Menu
