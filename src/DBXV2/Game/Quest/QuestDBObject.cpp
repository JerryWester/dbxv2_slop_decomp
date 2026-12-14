// XG::Game::Quest::QuestDBObject
#include "Game/Quest/QuestDBObject.h"

#include "XG/Heap.h"

// The name is released through the shared out-of-line std::string destructor
// (ICF sub_140020520).
namespace std {
extern template basic_string<char>::~basic_string();
}

namespace XG {
namespace Game {
namespace Quest {

// The battle system's dragon ball manager. GUESS: names.
struct DragonBallRecord {
    unsigned char m_unknown00[0x20];
    Eva::EmVector m_position20;
};
struct DragonBallManager {
    int Place(int index, const Eva::EmVector& position);  // sub_1401f3320
    DragonBallRecord* Get(int index);                     // sub_1401f3ba0
    int vf08();                                           // sub_1401f3d60
    void Remove(int index);                               // sub_1401f4300
};
struct DragonBallBattle {
    unsigned char m_unknown000[0x4a70];
    DragonBallManager* m_balls4a70;
};
extern DragonBallBattle* g_1415681c0;

void QuestDBObject::Collect(int item) {
    GrantDragonBallItem(item);
}

QuestDBObject::QuestDBObject() : m_index90(0), m_unka0(Eva::EmMathConst::vW), m_placedd0(0) {
    SetKind(2);
}

inline QuestDBObject::~QuestDBObject() {
    Release();
}

int QuestDBObject::Setup(int index, const Eva::EmVector& position) {
    if (DragonBallManager* balls = g_1415681c0->m_balls4a70) {
        balls->Place(index, position);
        m_index90 = index;
        m_position60 = position;
        m_placedd0 = 1;
        return 1;
    }
    return 0;
}

void QuestDBObject::Draw(Eva::EmDrawContext*) {
    if (TestFlags(0x10000000)) {
        TestFlags(0x20000000);
    }
}

void QuestDBObject::Create() {
    QuestObject::Create();
    SetFlags(0x10000000, 1);
    RegisterUpdateJob(0x14);
    RegisterDrawJob(0x17);
}

int QuestDBObject::vf08() {
    DragonBallManager* balls = g_1415681c0->m_balls4a70;
    if (balls) {
        return balls->vf08();
    }
    return 1;
}

int QuestDBObject::Remove(int index) {
    if (DragonBallManager* balls = g_1415681c0->m_balls4a70) {
        balls->Remove(index);
        m_placedd0 = 0;
        return 1;
    }
    return 0;
}

void QuestDBObject::Update(float) {
    if (!TestFlags(0x10000000)) {
        return;
    }
    DragonBallManager* balls = g_1415681c0->m_balls4a70;
    if (!balls) {
        return;
    }
    if (DragonBallRecord* record = balls->Get(m_index90)) {
        m_position60 = record->m_position20;
    }
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
