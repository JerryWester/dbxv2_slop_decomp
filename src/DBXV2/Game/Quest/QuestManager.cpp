#include "Game/Quest/QuestManager.h"
#include "Game/Common/ScrFade.h"
#include "Game/Quest/Cast/EventCast.h"
#include "Game/Quest/CastConductor.h"
#include "Game/Quest/QuestObjectPlacer.h"

namespace XG {
namespace Game {
namespace Quest {

extern Common::ScrFade* g_141568230;

// GUESS: what the quest waits for at +0x968.
struct QuestStep {
    virtual void vf00() = 0; virtual void vf01() = 0; virtual void vf02() = 0; virtual void vf03() = 0;
    virtual void vf04() = 0; virtual void vf05() = 0; virtual void vf06() = 0; virtual void vf07() = 0;
    virtual void vf08() = 0; virtual void vf09() = 0; virtual void vf10() = 0; virtual void vf11() = 0;
    virtual void vf12() = 0; virtual void vf13() = 0; virtual void vf14() = 0;
    virtual int IsReady() = 0;  // slot 15
};

// The object at +0x930 (network, not read).
struct QuestNetwork {
    void SetAreaLeader(int area, int slot);                         // 0x1408053e0
    void OnAreaChange(Cast::EventCast* cast, int master, int old);  // 0x140805430
};

// GUESS: two services whose hooks are empty and folded (0x14001f580).
struct QuestService {
    void Start();
    void Stop();
};
extern QuestService* g_141568330;
extern QuestService* g_141568338;

// The battle system as the quest system uses it.
struct ManagerMob {
    unsigned char m_unknown0000[0x58];
    unsigned int m_flags58;
    unsigned char m_unknown005c[0x2300 - 0x5c];
    int m_player2300;
};
struct ManagerObject {
    virtual void vf00() = 0; virtual void vf01() = 0; virtual void vf02() = 0; virtual void vf03() = 0;
    virtual void vf04() = 0; virtual void vf05() = 0; virtual void vf06() = 0; virtual void vf07() = 0;
    virtual void vf08() = 0; virtual void vf09() = 0; virtual void vf10() = 0; virtual void vf11() = 0;
    virtual void vf12() = 0; virtual void vf13() = 0; virtual void vf14() = 0; virtual void vf15() = 0;
    virtual void vf16() = 0; virtual void vf17() = 0; virtual void vf18() = 0; virtual void vf19() = 0;
    virtual void vf20() = 0; virtual void vf21() = 0; virtual void vf22() = 0; virtual void vf23() = 0;
    virtual void vf24() = 0; virtual void vf25() = 0;
    virtual void vf26(float scale) = 0;
    virtual void vf27(float scale) = 0;
};
struct ManagerBattle {
    ManagerMob* GetMob(int team) {
        return static_cast<unsigned int>(team) >= 14 ? nullptr : m_mobs3a58[team];
    }
    ManagerObject* GetObject(int slot) {
        return static_cast<unsigned int>(slot) >= 8 ? nullptr : m_objectsd140[slot];
    }

    unsigned char m_unknown0000[0x3a58];
    ManagerMob* m_mobs3a58[14];
    unsigned char m_unknown3ac8[0xd140 - 0x3ac8];
    ManagerObject* m_objectsd140[8];
};
extern ManagerBattle* g_1415681c0;

struct QuestSoundObj {
    void Stop(int a, int b);  // sub_140363f80
};

struct QuestSoundHandle {
    QuestSoundObj* GetObj();  // sub_140361260
};

extern void sub_140363290(int* out_status, void* handle);

static inline void ClearSlot(QuestSlotEntry& slot) {
    if (slot.ptr != nullptr) {
        delete slot.ptr;
        slot.ptr = nullptr;
    }
    slot.unk08 = -1;
    slot.unk10 = 0;
}

QuestManager::QuestManager()
    : m_sub20(0x13, nullptr),
      m_sub38(2, nullptr),
      m_sub50(4, nullptr),
      m_sub68(3, nullptr),
      m_unk88(nullptr),
      m_unk90(nullptr),
      m_unk98(nullptr),
      m_unka0(nullptr),
      m_unka8(-1),
      m_unkb0(nullptr),
      m_unkb8(nullptr),
      m_unkc0(0),
      m_flagsc8(0),
      m_unkd0(nullptr),
      m_unk3d8(0),
      m_waiting3dc(0),
      m_unk3e0(0),
      m_unk3e4(-1),
      m_unk3e8(-1),
      m_unk440(nullptr),
      m_unk448(-1),
      m_ids44c(),
      m_ids458(),
      m_unk468(nullptr),
      m_listKind470(1),
      m_listIndex474(0),
      m_unk490(0),
      m_unk8f0(0),
      m_unkb70(nullptr) {
    for (int i = 0; i < 3; ++i) {
        m_ids44c[i] = -1;
        m_ids458[i] = -1;
    }
    for (int i = 0; i < 7; ++i) {
        m_slots498[i].ptr = new (nullptr, -1, nullptr) QuestSlotObj();
    }
    for (int i = 0; i < 2; ++i) {
        m_slots540[i].ptr = new (nullptr, -1, nullptr) QuestSlotObj();
    }
    for (int i = 0; i < 20; ++i) {
        m_slots570[i].ptr = new (nullptr, -1, nullptr) QuestSlotObj();
    }
    for (int i = 0; i < 50; ++i) {
        m_ptrs760[i] = nullptr;
    }
    m_slota30.Reset();
    SetMode(1);
}

QuestManager::~QuestManager() {
    for (int i = 0; i < 7; ++i) {
        ClearSlot(m_slots498[i]);
    }
    for (int i = 0; i < 2; ++i) {
        ClearSlot(m_slots540[i]);
    }
    for (int i = 0; i < 20; ++i) {
        ClearSlot(m_slots570[i]);
    }
    Finalize();
    if (m_soundb78.m_sound28 != nullptr) {
        int status = 0;
        sub_140363290(&status, m_soundb78.m_sound28);
        if (status != 0) {
            static_cast<QuestSoundHandle*>(m_soundb78.m_sound28)->GetObj()->Stop(0, 0);
        }
    }
}

void QuestManager::SetFlag2000() {
    m_flagsc8 |= 0x2000;
}

int QuestManager::UpdateStep() {
    if (m_waiting3dc != 0) {
        QuestStep* step = GetStep();
        if (step != nullptr && !step->IsReady()) {
            return 0;
        }
        m_waiting3dc = 0;
    }
    return 1;
}

void QuestManager::StartListed() {
    if (static_cast<size_t>(m_listIndex474) < m_list478.size()) {
        StartQuest(m_listKind470, m_list478[m_listIndex474], 0);
    }
}

void QuestManager::SetMobFlag4(int team, int is_off) {
    ManagerMob* mob = g_1415681c0->GetMob(team);
    if (mob != nullptr) {
        if (is_off) {
            mob->m_flags58 &= ~4u;
        } else {
            mob->m_flags58 |= 4;
        }
    }
}

void QuestManager::SetFlag(unsigned __int64 flag, int on) {
    if (on) {
        m_flagsc8 |= flag;
    } else {
        m_flagsc8 &= ~flag;
    }
}

// Gives an object of the stage the size of the member that holds a place.
void QuestManager::SetObjectScale(int team, int slot) {
    if (team < 0 || team >= 7 || slot < 0 || slot >= 8) {
        return;
    }
    ManagerBattle* battle = g_1415681c0;
    if (battle != nullptr) {
        ManagerMob* mob = battle->GetMob(team);
        if (mob != nullptr) {
            Cast::EventCast* cast = FindCast(mob->m_player2300);
            if (cast != nullptr) {
                ManagerObject* object = battle->GetObject(slot);
                if (object != nullptr) {
                    float scale = cast->m_spec40.GetScale();
                    object->vf27(scale);
                    scale = cast->m_spec40.GetScale();
                    object->vf26(scale);
                }
            }
        }
    }
}

void QuestManager::ShowStageParts(int value) {
    QuestObjectPlacer* placer = GetPlacer();
    if (placer != nullptr) {
        placer->ShowStageParts(value);
    }
}

void QuestManager::SetFadeAlpha(float alpha) {
    Common::ScrFade* fade = g_141568230;
    if (fade != nullptr) {
        fade->SetAlphaFloat(alpha);
    }
}

void QuestManager::SetFadeSubScene(unsigned int sub_scene) {
    Common::ScrFade* fade = g_141568230;
    if (fade != nullptr) {
        fade->SetSubScene(sub_scene);
    }
}

void QuestManager::SetPreviews(const QuestSlotObj* entry) {
    if (entry != nullptr) {
        *m_slots540[0].ptr = *entry;
        m_slots540[0].ptr->m_id90 = 0x78;
        m_slots540[0].unk10 = 1;
        *m_slots540[1].ptr = *entry;
        m_slots540[1].ptr->m_id90 = 0x79;
        m_slots540[1].unk10 = 1;
        m_slots540[1].ptr->m_unknown20 = 800;
        m_slots540[1].ptr->m_unknown30 = 800;
    }
}

void QuestManager::SetMember(int index, const QuestSlotObj* entry) {
    if (index >= 0 && static_cast<unsigned int>(index) < 7) {
        *m_slots498[index].ptr = *entry;
        m_slots498[index].ptr->m_id90 = index + 0x32;
        m_slots498[index].unk10 = 1;
    }
}

void QuestManager::SetMemberUser(int index, __int64 user) {
    if (index >= 0 && static_cast<unsigned int>(index) < 7) {
        m_slots498[index].unk08 = user;
    }
}

// The hooks are empty, so what kind decides is not visible any more.
void QuestManager::RefreshServices(int kind) {
    if (kind) {
        g_141568338->Start();
        g_141568330->Start();
    } else {
        g_141568338->Stop();
        g_141568330->Stop();
    }
}

void QuestManager::SetList(int kind, std::vector<int> quests) {
    m_listKind470 = kind;
    m_listIndex474 = 0;
    m_list478.clear();
    m_list478 = quests;
}

int QuestManager::NextListed() {
    int next = m_listIndex474 + 1;
    if (static_cast<size_t>(next) < m_list478.size()) {
        m_listIndex474 = next;
        return 1;
    }
    return 0;
}

void QuestManager::SetAreaLeader(int area, int slot) {
    QuestNetwork* network = GetNetwork();
    if (network != nullptr) {
        network->SetAreaLeader(area, slot);
    }
}

void QuestManager::OnAreaChange(Cast::EventCast* cast, int master, int old) {
    QuestNetwork* network = GetNetwork();
    if (network != nullptr) {
        network->OnAreaChange(cast, master, old);
    }
}

void QuestManager::CallCastSlot4() {
    CastConductor* casts = GetCasts();
    if (casts != nullptr) {
        casts->CallSlot4();
    }
}

void QuestManager::UnmarkStage(int stage) {
    for (auto it = m_marked428.begin(); it != m_marked428.end(); ++it) {
        if (*it == stage) {
            m_marked428.erase(it);
            return;
        }
    }
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
