#include "Game/Quest/EDemo/EventDemoActor.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {
namespace EDemo {

// GUESS: the event cast a QML id resolves to; only the virtual slots and
// flags used here are placed.
class DemoEventCast {
public:
    virtual void vf00();
#define XG_DEMO_CAST_SLOT(n) virtual void vf##n();
    XG_DEMO_CAST_SLOT(01) XG_DEMO_CAST_SLOT(02) XG_DEMO_CAST_SLOT(03) XG_DEMO_CAST_SLOT(04)
    XG_DEMO_CAST_SLOT(05) XG_DEMO_CAST_SLOT(06) XG_DEMO_CAST_SLOT(07) XG_DEMO_CAST_SLOT(08)
    XG_DEMO_CAST_SLOT(09) XG_DEMO_CAST_SLOT(10) XG_DEMO_CAST_SLOT(11) XG_DEMO_CAST_SLOT(12)
    XG_DEMO_CAST_SLOT(13) XG_DEMO_CAST_SLOT(14) XG_DEMO_CAST_SLOT(15) XG_DEMO_CAST_SLOT(16)
    XG_DEMO_CAST_SLOT(17) XG_DEMO_CAST_SLOT(18) XG_DEMO_CAST_SLOT(19) XG_DEMO_CAST_SLOT(20)
    XG_DEMO_CAST_SLOT(21) XG_DEMO_CAST_SLOT(22) XG_DEMO_CAST_SLOT(23) XG_DEMO_CAST_SLOT(24)
    XG_DEMO_CAST_SLOT(25) XG_DEMO_CAST_SLOT(26) XG_DEMO_CAST_SLOT(27) XG_DEMO_CAST_SLOT(28)
    XG_DEMO_CAST_SLOT(29) XG_DEMO_CAST_SLOT(30) XG_DEMO_CAST_SLOT(31) XG_DEMO_CAST_SLOT(32)
    XG_DEMO_CAST_SLOT(33) XG_DEMO_CAST_SLOT(34) XG_DEMO_CAST_SLOT(35) XG_DEMO_CAST_SLOT(36)
    XG_DEMO_CAST_SLOT(37) XG_DEMO_CAST_SLOT(38) XG_DEMO_CAST_SLOT(39) XG_DEMO_CAST_SLOT(40)
    XG_DEMO_CAST_SLOT(41) XG_DEMO_CAST_SLOT(42) XG_DEMO_CAST_SLOT(43) XG_DEMO_CAST_SLOT(44)
    XG_DEMO_CAST_SLOT(45) XG_DEMO_CAST_SLOT(46) XG_DEMO_CAST_SLOT(47) XG_DEMO_CAST_SLOT(48)
    XG_DEMO_CAST_SLOT(49) XG_DEMO_CAST_SLOT(50) XG_DEMO_CAST_SLOT(51) XG_DEMO_CAST_SLOT(52)
    XG_DEMO_CAST_SLOT(53) XG_DEMO_CAST_SLOT(54) XG_DEMO_CAST_SLOT(55) XG_DEMO_CAST_SLOT(56)
    XG_DEMO_CAST_SLOT(57) XG_DEMO_CAST_SLOT(58) XG_DEMO_CAST_SLOT(59) XG_DEMO_CAST_SLOT(60)
    XG_DEMO_CAST_SLOT(61) XG_DEMO_CAST_SLOT(62) XG_DEMO_CAST_SLOT(63) XG_DEMO_CAST_SLOT(64)
    XG_DEMO_CAST_SLOT(65) XG_DEMO_CAST_SLOT(66) XG_DEMO_CAST_SLOT(67) XG_DEMO_CAST_SLOT(68)
    XG_DEMO_CAST_SLOT(69) XG_DEMO_CAST_SLOT(70) XG_DEMO_CAST_SLOT(71) XG_DEMO_CAST_SLOT(72)
    XG_DEMO_CAST_SLOT(73) XG_DEMO_CAST_SLOT(74)
#undef XG_DEMO_CAST_SLOT
    virtual int IsMotionReady();  // slot 75 (+0x258)
    virtual void vf76();
    virtual void vf77();
    virtual void vf78();
    virtual void vf79();
    virtual void vf80();
    virtual void vf81();
    virtual void vf82();
    virtual void vf83();
    virtual void vf84();
    virtual int GetMotion();    // slot 85 (+0x2a8)
    virtual void vf86();
    virtual int GetMotionId();  // slot 87 (+0x2b8)

    unsigned char m_unknown008[0x2f8 - 0x8];
    unsigned int m_state2f8;  // bit 0x10: busy
    unsigned int m_flags2fc;  // bit 0x200: held by an event demo
};

}  // namespace EDemo
}  // namespace Quest
}  // namespace Game
}  // namespace XG

XG::Game::Quest::EDemo::DemoEventCast* QmlIdToEventCast(int id);

namespace XG {
namespace Game {
namespace Quest {
namespace EDemo {

inline void EventDemoActor::Unbind() {
    DemoEventCast* cast = QmlIdToEventCast(m_cast08);
    if (cast) {
        cast->m_flags2fc &= ~0x200u;
    }
    m_cast08 = -1;
}

EventDemoActor::EventDemoActor() : m_cast08(-1) {
    Unbind();
}

inline EventDemoActor::~EventDemoActor() {
    Unbind();
}

int EventDemoActor::GetMotion() {
    DemoEventCast* cast = QmlIdToEventCast(m_cast08);
    if (cast) {
        return cast->GetMotion();
    }
    return -1;
}

int EventDemoActor::IsReady(int motion) {
    DemoEventCast* cast = QmlIdToEventCast(m_cast08);
    if (!cast) {
        return 1;
    }
    if (cast->m_state2f8 & 0x10) {
        return 0;
    }
    if (!cast->IsMotionReady()) {
        return 0;
    }
    if (motion < 0) {
        return 1;
    }
    if (cast->GetMotionId() == motion) {
        return 1;
    }
    return 0;
}

void EventDemoActor::Bind(int id) {
    m_cast08 = id;
    DemoEventCast* cast = QmlIdToEventCast(id);
    if (!cast) {
        Unbind();
        return;
    }
    cast->m_flags2fc |= 0x200;
}

void EventDemoActor::Release() {
    Unbind();
}

}  // namespace EDemo
}  // namespace Quest
}  // namespace Game
}  // namespace XG
