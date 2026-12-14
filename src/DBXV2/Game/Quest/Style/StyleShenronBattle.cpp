#include "XG/Heap.h"
#include "XG/HeapManager.h"
#include "Game/Quest/Style/StyleShenronBattle.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Style {

// GUESS: names. The battle system's field (+0x4a58) and the quest system's
// character lookup.
struct ShenronBattleSystem {
    unsigned char m_unknown0000[0x4a58];
    void* m_field4a58;
};
struct ShenronQuestSystem {
    void* FindChara(int team);  // sub_140813f80
};
extern ShenronBattleSystem* g_1415681c0;
extern ShenronQuestSystem* g_1415681b8;

StyleShenronBattle::StyleShenronBattle() {
    m_erode18 = XG_NEW Battle::ShenronErodeManager();
    m_controller20 = XG_NEW Battle::ShenronController();
    m_resource28 = XG_NEW Battle::ShenronBattleResouce();
}

inline StyleShenronBattle::~StyleShenronBattle() {
    if (m_erode18 != nullptr) {
        delete m_erode18;
        m_erode18 = nullptr;
    }
    if (m_controller20 != nullptr) {
        delete m_controller20;
        m_controller20 = nullptr;
    }
    if (m_resource28 != nullptr) {
        delete m_resource28;
        m_resource28 = nullptr;
    }
}

void StyleShenronBattle::SetMode(int mode) {
    if (static_cast<unsigned int>(mode) <= 2 && m_mode10 != mode) {
        m_mode10 = mode;
    }
}

void StyleShenronBattle::ResetErode() {
    if (m_erode18 != nullptr) {
        m_erode18->Reset();
    }
}

void StyleShenronBattle::vf16() {
    if (m_erode18 != nullptr) {
        delete m_erode18;
        m_erode18 = nullptr;
    }
    if (m_controller20 != nullptr) {
        delete m_controller20;
        m_controller20 = nullptr;
    }
    if (m_resource28 != nullptr) {
        delete m_resource28;
        m_resource28 = nullptr;
    }
}

int StyleShenronBattle::GetErodeState() {
    if (m_erode18 == nullptr) {
        return -1;
    }
    return m_erode18->GetState();
}

void StyleShenronBattle::vf02() {
    m_resource28->Load();
}

int StyleShenronBattle::vf01() {
    return m_resource28->IsLoaded();
}

void StyleShenronBattle::Count() {
    m_count14++;
}

void StyleShenronBattle::PlayEffect(int a, int b, Eva::EmVector pos, void* owner, int c, int d) {
    if (m_controller20 != nullptr && m_controller20->m_effectf0 != nullptr) {
        m_controller20->m_effectf0->Play(a, b, pos, owner, c, d);
    }
}

void StyleShenronBattle::ShowErode(int show) {
    if (m_erode18 != nullptr && g_1415681c0->m_field4a58 != nullptr) {
        if (show) {
            m_erode18->Show();
        } else {
            m_erode18->Hide();
        }
    }
}

void StyleShenronBattle::vf05() {
    if (m_erode18 != nullptr && m_controller20 != nullptr) {
        m_erode18->Start();
        ShenronQuestSystem* quest = g_1415681b8;
        if (quest != nullptr) {
            m_controller20->Setup(m_resource28);
            m_controller20->Reset();
            m_controller20->SetTarget(quest->FindChara(0));
            m_controller20->SetErodeSubject(m_erode18->GetSubject());
        }
    }
}

void StyleShenronBattle::SetPhase(int kind, int phase) {
    if (kind == 0) {
        m_controller20->SetPhase(phase);
    }
}

void StyleShenronBattle::SetPoints(const void* first, const void* second, int enable) {
    if (m_controller20 != nullptr) {
        m_controller20->ClearPoints();
        if (enable) {
            m_controller20->BeginPoints();
            m_controller20->SetPoint(0, first);
            m_controller20->SetPoint(1, second);
        } else {
            m_controller20->ResetPoints();
        }
    }
}

void StyleShenronBattle::Update(float dt) {
    if (m_erode18 != nullptr && m_controller20 != nullptr) {
        m_controller20->Update();
        m_erode18->Update(dt);
    }
}

}  // namespace Style
}  // namespace Quest
}  // namespace Game
}  // namespace XG
