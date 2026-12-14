#include "Game/Quest/EDemo/EventDemoScene.h"
#include "XG/Heap.h"

#include <string>

// The name is cleared and refilled through the shared out-of-line std::string
// members (sub_140041a50, sub_140041b20).
namespace std {
extern template basic_string<char>::~basic_string();
extern template basic_string<char>& basic_string<char>::assign(const char*, size_t);
}

namespace XG {
namespace Game {
namespace Quest {

int GetPlayerCount();  // 0x140815fa0

namespace EDemo {

namespace {

// GUESS: the battle system (dat_1415681c0); +0x4a80 holds the battle state
// that plays event demos.
struct DemoBattleState {
    void PlayDemo(int demo, int id, int flags, int m0, int m1, int m2, int m3, int m4, int m5,
                  int m6, float speed, const char* name);  // sub_140184510
};

struct DemoBattleSystem {
    unsigned char m_unknown0000[0x4a80];
    DemoBattleState* m_state4a80;
};

}  // namespace

extern DemoBattleSystem* g_1415681c0;

EventDemoScene::EventDemoScene()
    : m_demo110(-1), m_value114(-1), m_motion118(-1), m_flags11c(0), m_speed120(0.0f) {
    Reset();
}

inline EventDemoScene::~EventDemoScene() {
    Reset();
}

int EventDemoScene::Play() {
    if (m_value114 < 0) {
        return 1;
    }
    for (int i = 0; i < GetPlayerCount(); ++i) {
        if (!m_actors08[i].IsReady(m_motion118)) {
            return 0;
        }
    }
    m_talke8.Update();
    DemoBattleSystem* battle = g_1415681c0;
    if (battle) {
        DemoBattleState* state = battle->m_state4a80;
        if (state) {
            state->PlayDemo(m_demo110, m_value114, m_flags11c, m_actors08[0].GetMotion(),
                            m_actors08[1].GetMotion(), m_actors08[2].GetMotion(),
                            m_actors08[3].GetMotion(), m_actors08[4].GetMotion(),
                            m_actors08[5].GetMotion(), m_actors08[6].GetMotion(), m_speed120,
                            m_name128.c_str());
        }
    }
    return 1;
}

void EventDemoScene::SetActorMotion(int actor, int cast) {
    if (actor >= 0 && actor < GetPlayerCount()) {
        m_actors08[actor].Bind(cast);
    }
}

void EventDemoScene::Setup(int demo, int id, int motion, int flags, float speed,
                           const char* name) {
    if (id < 0) {
        return;
    }
    m_flags11c = flags;
    m_speed120 = speed;
    m_demo110 = demo;
    m_value114 = id;
    m_motion118 = motion;
    m_name128.clear();
    if (name) {
        m_name128.assign(name);
    }
}

void EventDemoScene::SetTalk(int cast, int kind, int talk, int voice, int time, int wait) {
    m_talke8.Set(cast, kind, talk, voice, time, wait, 1);
}

void EventDemoScene::SetTalkId(int message) {
    m_talke8.SetMessage(message);
}

void EventDemoScene::Reset() {
    for (int i = 0; i < 14; ++i) {
        m_actors08[i].Release();
    }
    m_talke8.Reset();
    m_demo110 = -1;
    m_value114 = -1;
    m_flags11c = 0;
    m_speed120 = 0.0f;
    m_motion118 = -1;
    m_name128.clear();
}

}  // namespace EDemo
}  // namespace Quest
}  // namespace Game
}  // namespace XG
