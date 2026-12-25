// XG::Game::Quest::Cast::EventCastNpc
#include "Game/Quest/Cast/EventCastNpc.h"

#include <string.h>

#include "XG/Heap.h"
#include "Game/Battle/MobVfxParam.h"
#include "Game/Quest/Cast/CastViews.h"
#include "Game/Quest/EventDemo.h"
#include "Game/Quest/QuestNpcObject.h"
#include "Game/Quest/QuestObjectManager.h"

namespace XG {
namespace Game {
namespace Quest {

int sub_14080aa80(const char* code);

namespace Cast {

void sub_14017ab20(EventMobSpec* spec, int costume);

// GUESS: the fighter's number in the cast, as EventCastFigure writes it.
struct NpcMob {
    unsigned char m_unknown0000[0x2300];
    int m_player2300;
};

// The gate lock of the field (+0x1b4a8), see Event/ChangeView.h.
struct NpcGateLock {
    void Lock(int force, int gate);  // 0x1401ad870
    void Unlock();                   // 0x1401adae0
};
struct NpcField {
    unsigned char m_unknown00000[0x1b4a8];
    NpcGateLock m_gates1b4a8;
};

// The talk request (dat_141581a00). Its parameters are bytes.
struct NpcQobj {
    void Request(unsigned char kind, unsigned char npc, unsigned char value, unsigned char command);  // 0x14021ffd0
};
extern NpcQobj* g_141581a00;

namespace {

// As in EventCastMob::SetQuestCharaIndex.
inline void SetQuestCharaIndex(EventMobSpec* spec, int index) {
    if (index < 0) {
        return;
    }
    int base;
    if (static_cast<unsigned int>(index) < 7) {
        base = 0x32;
    } else if (static_cast<unsigned int>(index) < 9) {
        base = 0x71;
    } else if (static_cast<unsigned int>(index) < 0x1d) {
        base = 0x83;
    } else {
        return;
    }
    spec->SetQuestChara(index + base);
    CastQuestChara* chara = static_cast<CastQuestChara*>(spec->GetQuestChara());
    if (chara == nullptr) {
        return;
    }
    int costume = chara->m_value04;
    spec->SetChara(chara->m_chara00, 0);
    sub_14017ab20(spec, costume);
}

inline void PlaySpawnEffect(EventCast* cast, int value) {
    if (cast->IsSpawned() && !cast->m_flags2fc.b19) {
        cast->PlayEffect(0, value, 0);
    }
}

inline void SetupDemo(CastQuestSystem* quest, int demo, int id, int gate, int point, float speed, const char* name) {
    if (quest->m_demo910 != nullptr) {
        quest->m_demo910->Setup(demo, id, gate, point, speed, name);
    }
}
inline void SetDemoMotion(CastQuestSystem* quest, int actor, int motion) {
    if (quest->m_demo910 != nullptr) {
        quest->m_demo910->SetActorMotion(actor, motion);
    }
}
inline void SetDemoTalk(CastQuestSystem* quest, int cast, int kind, int talk, int voice, int time, int wait) {
    if (quest->m_demo910 != nullptr) {
        quest->m_demo910->SetTalk(cast, kind, talk, voice, time, wait, 0);
    }
}
inline void StartDemo(CastQuestSystem* quest, int lock, int force) {
    if (quest->m_demo910 != nullptr) {
        quest->m_demo910->Start(lock, force);
    }
}

}  // namespace

EventCastNpc::EventCastNpc() : m_value470(-1), m_value474(0), m_value478(0) {
    m_flags2f8.b28 = 1;
    m_flags2f8.b29 = 1;
    m_flags2f8.b30 = 0;
    m_flags2f8.b31 = 0;
    m_state358 = 2;
    memset(m_players47c, 0, sizeof(m_players47c));
}

// Defined inline next to the vtable: the deleting destructor expands it, the
// ones of the derived classes call it.
inline EventCastNpc::~EventCastNpc() {}

Battle::Mob* EventCastNpc::vf37() {
    if (g_1415681c0 != nullptr) {
        EventCast* cast = QmlIdToEventCast(GetTeam());
        if (cast != nullptr && cast != this && cast->vf75()) {
            return cast->vf37();
        }
    }
    return nullptr;
}

QuestNpcObject* EventCastNpc::vf38() {
    if (g_1415681b8 != nullptr && g_1415681b8->m_objects918 != nullptr) {
        QuestObjectManager* objects = g_1415681b8->m_objects918;
        for (int i = 0; i < objects->GetCount(); ++i) {
            QuestObject* object = objects->sub_1408015c0(i);
            if (object != nullptr && object->GetKind() == 1) {
                QuestNpcObject* npc = static_cast<QuestNpcObject*>(object);
                int id = npc->m_castIda0;
                if (id == GetPlayerIndex()) {
                    return npc;
                }
            }
        }
    }
    return nullptr;
}

void EventCastNpc::vf02(void* party) {
    memset(m_players47c, 0, sizeof(m_players47c));
    if (sub_14080aa80(m_spec40.GetCode())) {
        CastQuestSystem* quest = g_1415681b8;
        int index = quest->FindPartner(m_spec40.GetCostume());
        if (index >= 0) {
            SetQuestCharaIndex(&m_spec40, index + 9);
            m_flags2fc.b29 = 1;
        }
    }
}

void EventCastNpc::vf130(int id, int value) {
    if (value >= 0 && value < GetPlayerCount()) {
        m_players47c[value] = 1;
    }
}

void EventCastNpc::vf107() {
    if (!m_flags2fc.b19) {
        NpcQobj* requests = g_141581a00;
        requests->Request(1, 0xff, GetPlayerIndex(), 4);
    }
    m_flags2f8.b2 = 0;
    PlaySpawnEffect(this, 0);
    vf22();
    EventCast* fighter = QmlIdToEventCast(GetTeam());
    if (fighter != nullptr) {
        fighter->m_flags2fc.b19 = 1;
        fighter->m_flags2f8.b2 = 1;
        PlaySpawnEffect(fighter, 1);
        if (fighter->vf67()) {
            fighter->JoinAlly();
        }
        fighter->m_flags2f8.b27 = 0;
        fighter->m_flags2f8.b20 = 1;
        fighter->m_flags2fc.b19 = 0;
    }
    QuestNpcObject* object = vf38();
    CastBattle* battle = g_1415681c0;
    int elsewhere = 0;
    if (battle != nullptr) {
        int stage = battle->m_local6f20;
        elsewhere = stage != GetStage();
    }
    if (elsewhere) {
        // It stands on another stage: only the gate there opens.
        EventCast* cast = QmlIdToEventCast(GetTeam());
        if (cast != nullptr) {
            cast->m_flags2fc.b19 = 1;
            if (cast->CanTalk()) {
                cast->SetAction(1, 2);
            }
            NpcField* field = reinterpret_cast<NpcField*>(battle->m_field4a58);
            if (field != nullptr) {
                int force = cast->m_kind2dc != 1;
                field->m_gates1b4a8.Lock(force, cast->GetStage());
                field->m_gates1b4a8.Unlock();
            }
            cast->m_flags2fc.b19 = 0;
            cast->vf22();
            cast->vf23();
        }
    } else if (object != nullptr) {
        NpcMob* mob = reinterpret_cast<NpcMob*>(vf37());
        if (mob == nullptr) {
            sub_140183ff0("Warning! ReplaceNpcMob NotLoad! [NPC_ID:%d][MOB_ID:%d]", GetPlayerIndex(), GetTeam());
        } else {
            EventCast* cast = QmlIdToEventCast(mob->m_player2300);
            if (cast == nullptr) {
                sub_140183ff0("Warning! ReplaceNpc! [NPC_ID:%d]", mob->m_player2300);
            } else {
                cast->m_flags2fc.b19 = 1;
                cast->SetPosition(object->GetPosition(), object->GetAxis());
                cast->vf65(2, 0x3c, 0, -1.0f, -1.0f, -1.0f);
                object->vf15(1);
                object->SetFlags(0x80000000, 0);
                cast->m_flags2fc.b19 = 0;
                CastQuestSystem* quest = g_1415681b8;
                if (quest != nullptr) {
                    if (quest->m_objects918 != nullptr) {
                        quest->m_objects918->RequestRemove(object);
                    }
                    if (m_links2e8 == nullptr || (m_flags304 & 2)) {
                        int talk = cast->m_kind2dc != 1 ? 12 : 7;
                        SetupDemo(quest, 0, 7, cast->GetStage(), -1, 0.0f, nullptr);
                        SetDemoMotion(quest, 0, cast->GetPlayerIndex());
                        SetDemoTalk(quest, cast->GetPlayerIndex(), 1, talk, 7, 1000, 1);
                        StartDemo(quest, 1, 0);
                    }
                }
            }
        }
    }
}

void EventCastNpc::vf151(CastVfxOwner* owner, int type, int id, int effect, int position, int axis) {
    if (owner == nullptr) {
        return;
    }
    QuestNpcObject* object = vf38();
    if (object == nullptr) {
        return;
    }
    owner->m_body08 = object->m_modelc8 != nullptr ? reinterpret_cast<Battle::MobBody*>(object->m_modelc8->m_chara10) : nullptr;
    Vfx::Manager* vfx = Vfx::Manager::GetInstancePtr();
    MobVfxParam param;
    param.m_owner08 = reinterpret_cast<Vfx::IVfxOwner*>(owner);
    param.m_effectId00 = effect;
    param.m_pos10 = position ? *object->GetPosition() : Eva::EmMathConst::vZero;
    param.m_dir20 = axis ? *object->GetAxis() : Eva::EmMathConst::vZero;
    vfx->Play(&param, type, id, 0, -1, -1);
    owner->m_body08 = nullptr;
}

EventCastNpcCharaAnim::EventCastNpcCharaAnim() {
    m_state358 = 6;
}

EventCastShenron::EventCastShenron() {
    m_state358 = 5;
}

}  // namespace Cast
}  // namespace Quest
}  // namespace Game
}  // namespace XG
