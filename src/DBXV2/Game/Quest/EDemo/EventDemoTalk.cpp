#include "Game/Quest/EDemo/EventDemoTalk.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {
namespace EDemo {

namespace {

// GUESS: the speaking cast's state block at +0x40 (the shared getters
// 0x1400433d0 / 0x1400431a0 read +0x10 / +0xc).
struct TalkCastState {
    int GetFace() const;  // ICF 0x1400433d0
    int GetPose() const;  // ICF 0x1400431a0
};

class TalkEventCast {
public:
    virtual void vf00();
#define XG_TALK_CAST_SLOT(n) virtual void vf##n();
    XG_TALK_CAST_SLOT(01) XG_TALK_CAST_SLOT(02) XG_TALK_CAST_SLOT(03) XG_TALK_CAST_SLOT(04)
    XG_TALK_CAST_SLOT(05) XG_TALK_CAST_SLOT(06) XG_TALK_CAST_SLOT(07) XG_TALK_CAST_SLOT(08)
    XG_TALK_CAST_SLOT(09) XG_TALK_CAST_SLOT(10) XG_TALK_CAST_SLOT(11) XG_TALK_CAST_SLOT(12)
    XG_TALK_CAST_SLOT(13) XG_TALK_CAST_SLOT(14) XG_TALK_CAST_SLOT(15) XG_TALK_CAST_SLOT(16)
    XG_TALK_CAST_SLOT(17) XG_TALK_CAST_SLOT(18) XG_TALK_CAST_SLOT(19) XG_TALK_CAST_SLOT(20)
    XG_TALK_CAST_SLOT(21) XG_TALK_CAST_SLOT(22) XG_TALK_CAST_SLOT(23) XG_TALK_CAST_SLOT(24)
    XG_TALK_CAST_SLOT(25) XG_TALK_CAST_SLOT(26) XG_TALK_CAST_SLOT(27) XG_TALK_CAST_SLOT(28)
    XG_TALK_CAST_SLOT(29) XG_TALK_CAST_SLOT(30) XG_TALK_CAST_SLOT(31) XG_TALK_CAST_SLOT(32)
    XG_TALK_CAST_SLOT(33) XG_TALK_CAST_SLOT(34) XG_TALK_CAST_SLOT(35) XG_TALK_CAST_SLOT(36)
#undef XG_TALK_CAST_SLOT
    virtual void* GetSpeaker();  // slot 37 (+0x128)

    unsigned char m_unknown008[0x40 - 0x8];
    TalkCastState m_state40;
    unsigned char m_unknown041[0x368 - 0x41];
    int m_value368;
};

// GUESS: the quest talk manager behind dat_1415681b8 +0x940.
struct TalkPlayer {
    void Play(void* speaker, int talk, int once, int voice, int wait);  // sub_1407bac00
};

struct TalkManager {
    TalkPlayer* GetPlayer();  // 0x140022660 (shared getter of +0x20)
};

struct TalkQuestSystem {
    unsigned char m_unknown000[0x940];
    TalkManager* m_talk940;

    void PlayTalk(void* speaker, int talk, int once, int voice, int wait) {
        if (m_talk940 && m_talk940->GetPlayer()) {
            m_talk940->GetPlayer()->Play(speaker, talk, once, voice, wait);
        }
    }
};

}  // namespace

extern TalkQuestSystem* g_1415681b8;

// Shows a talk message through the quest's talk manager. GUESS: names.
void sub_140819930(int message, int talk, int time, int pose, int a4, int voice, int once,
                   int face, int value, int a9, int a10);

}  // namespace EDemo
}  // namespace Quest
}  // namespace Game
}  // namespace XG

XG::Game::Quest::EDemo::TalkEventCast* QmlIdToEventCast(int id);

namespace XG {
namespace Game {
namespace Quest {
namespace EDemo {

inline void EventDemoTalk::Clear() {
    m_cast08 = -1;
    m_kind0c = -1;
    m_message10 = 0xc;
    m_talk14 = -1;
    m_time18 = 1000;
    m_voice1c = -1;
    m_wait20 = 1;
    m_enable24 = 0;
}

EventDemoTalk::EventDemoTalk() {
    Clear();
}

inline EventDemoTalk::~EventDemoTalk() {
    Clear();
}

void EventDemoTalk::SetMessage(int message) {
    if (message >= 0) {
        m_message10 = message;
    }
}

void EventDemoTalk::Set(int cast, int kind, int talk, int voice, int time, int wait, int enable) {
    if (cast >= 0 && talk >= 0) {
        m_voice1c = voice;
        m_time18 = time;
        m_wait20 = wait;
        m_enable24 = enable;
        m_cast08 = cast;
        m_kind0c = kind;
        m_talk14 = talk;
    }
}

void EventDemoTalk::Update() {
    switch (m_kind0c) {
    case 0: {
        if (m_cast08 < 0 || m_talk14 < 0) {
            return;
        }
        TalkEventCast* cast = QmlIdToEventCast(m_cast08);
        if (!cast) {
            return;
        }
        int value = cast->m_value368;
        int face = cast->m_state40.GetFace();
        int pose = cast->m_state40.GetPose();
        sub_140819930(m_message10, m_talk14, m_time18, pose, 0, m_voice1c, m_wait20 == 0, face,
                      value, -1, 0);
        break;
    }
    case 1: {
        TalkQuestSystem* system = g_1415681b8;
        if (!system || m_cast08 < 0 || m_talk14 < 0) {
            return;
        }
        TalkEventCast* cast = QmlIdToEventCast(m_cast08);
        if (!cast) {
            return;
        }
        void* speaker = cast->GetSpeaker();
        if (!speaker) {
            return;
        }
        system->PlayTalk(speaker, m_talk14, m_wait20 == 0, m_voice1c, m_enable24);
        break;
    }
    }
}

void EventDemoTalk::Reset() {
    Clear();
}

}  // namespace EDemo
}  // namespace Quest
}  // namespace Game
}  // namespace XG
