#include "Game/Quest/EventDemo.h"
#include "Game/Quest/AreaChange.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {

namespace {

// GUESS: the quest system (dat_1415681b8); only its area change is used.
struct DemoQuestSystem {
    unsigned char m_unknown000[0x908];
    AreaChange* m_areaChange908;
};

// GUESS: the battle system (dat_1415681c0); +0x4a80 holds the battle state
// whose +0x34 is 1 while the battle is ending.
struct DemoBattleState {
    unsigned char m_unknown00[0x34];
    int m_state34;
};

struct DemoBattleSystem {
    unsigned char m_unknown0000[0x4a80];
    DemoBattleState* m_state4a80;
};

}  // namespace

extern DemoQuestSystem* g_1415681b8;
extern DemoBattleSystem* g_1415681c0;

inline void EventDemo::Unlock() {
    if (m_locked0c) {
        DemoQuestSystem* system = g_1415681b8;
        if (system && system->m_areaChange908) {
            system->m_areaChange908->UnlockGate(m_gate10);
        }
        m_locked0c = 0;
    }
}

inline void EventDemo::Finish() {
    Unlock();
    m_active08 = 0;
    Stop();
}

inline void EventDemo::Clear() {
    Unlock();
    m_active08 = 0;
    m_gate10 = -1;
    m_scene18.Reset();
}

EventDemo::EventDemo() : m_active08(0), m_locked0c(0), m_gate10(-1) {
    Clear();
}

void EventDemo::Start(int lock, int force) {
    if (force) {
        m_scene18.Play();
        m_locked0c = lock;
        if (lock) {
            DemoQuestSystem* system = g_1415681b8;
            if (system && system->m_areaChange908) {
                system->m_areaChange908->LockGate(m_gate10, 0);
            }
        }
        m_scene18.Reset();
        return;
    }
    if (m_active08) {
        return;
    }
    m_locked0c = lock;
    if (lock) {
        DemoQuestSystem* system = g_1415681b8;
        if (system && system->m_areaChange908) {
            system->m_areaChange908->LockGate(m_gate10, 0);
        }
    }
    m_active08 = 1;
}

void EventDemo::SetActorMotion(int actor, int motion) {
    if (!m_active08) {
        m_scene18.SetActorMotion(actor, motion);
    }
}

void EventDemo::Setup(int demo, int id, int gate, int point, float speed, const char* name) {
    if (!m_active08) {
        m_gate10 = gate;
        m_scene18.Setup(demo, id, gate, point, speed, name);
    }
}

void EventDemo::SetTalk(int cast, int kind, int talk, int voice, int time, int wait, int) {
    if (!m_active08) {
        m_scene18.SetTalk(cast, kind, talk, voice, time, wait);
    }
}

void EventDemo::SetTalkId(int id) {
    if (!m_active08) {
        m_scene18.SetTalkId(id);
    }
}

void EventDemo::Stop() {
    Clear();
}

void EventDemo::Update() {
    if (!m_active08) {
        return;
    }
    if (!m_scene18.Play()) {
        return;
    }
    if (m_scene18.m_value114 >= 0) {
        m_scene18.Reset();
        return;
    }
    DemoBattleSystem* battle = g_1415681c0;
    if (battle && battle->m_state4a80 && battle->m_state4a80->m_state34 == 1) {
        return;
    }
    Finish();
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
