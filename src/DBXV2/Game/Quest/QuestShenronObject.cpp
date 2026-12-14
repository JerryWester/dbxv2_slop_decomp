// XG::Game::Quest::QuestShenronObject
#include "Game/Quest/QuestShenronObject.h"

#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {

// Borrowed views of external services; only the accessed members are typed.
// GUESS: names.

// The effect system that drives registered vfx owners.
struct QuestShenronVfxSystem {
    int IsReady();                                     // ICF 0x14019b3e0
    void RemoveOwner(Vfx::IVfxOwner* owner);           // sub_140963a60
};
extern QuestShenronVfxSystem* g_141568368;

// The Shenron that the quest's Shenron mode summons.
struct QuestShenron {
    void ReleaseNpc();                                 // sub_140244b70
    void SetNpc(QuestShenronObject* npc);              // sub_140245970
};

// The quest's current mode object (+0xa00 of the quest system).
struct QuestShenronMode {
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf10() = 0;
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual void vf14() = 0;
    virtual void vf15() = 0;
    virtual void vf16() = 0;
    virtual void vf17() = 0;
    virtual int GetKind() = 0;                         // [18] +0x90; 6 is Shenron
    QuestShenron* GetShenron();                        // ICF 0x140022660: +0x20
};

struct QuestShenronQuestSystem {
    int IsShenronMode() {
        if (!m_modea00) {
            return 0;
        }
        int shenron = m_modea00->GetKind() == 6;
        return shenron;
    }
    QuestShenron* GetShenron() { return m_modea00 ? m_modea00->GetShenron() : nullptr; }

    unsigned char m_unknown0000[0xa00];
    QuestShenronMode* m_modea00;
};
extern QuestShenronQuestSystem* g_1415681b8;

QuestShenronObject::QuestShenronObject() : m_vfxOwnere0(nullptr) {
    m_vfxOwnere0 = XG_NEW Battle::ShenronVfxOwner();
}

void QuestShenronObject::Create() { QuestNpcObject::Create(); }

inline void QuestShenronObject::Release() {
    QuestShenronVfxSystem* vfx = g_141568368;
    if (vfx && vfx->IsReady()) {
        vfx->RemoveOwner(m_vfxOwnere0);
    }
    if (m_vfxOwnere0) {
        delete m_vfxOwnere0;
        m_vfxOwnere0 = nullptr;
    }
    if (QuestShenronQuestSystem* quest = g_1415681b8) {
        if (quest->IsShenronMode()) {
            if (QuestShenron* shenron = quest->GetShenron()) {
                shenron->ReleaseNpc();
            }
        }
    }
    QuestNpcObject::Release();
}

void QuestShenronObject::vf03() {
    if (!m_modelc8) {
        return;
    }
    QuestNpcObject::vf03();
    m_vfxOwnere0->m_chara08 = m_modelc8->m_chara10;
    if (QuestShenronQuestSystem* quest = g_1415681b8) {
        if (quest->IsShenronMode()) {
            if (QuestShenron* shenron = quest->GetShenron()) {
                shenron->SetNpc(this);
            }
        }
    }
    m_modelc8->EndTalk();
    m_modelc8->m_playMotion7c = 0;
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
