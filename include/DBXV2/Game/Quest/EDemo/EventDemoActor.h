#pragma once

namespace XG {
namespace Game {
namespace Quest {
namespace EDemo {

// RTTI EDemo::EventDemoActor (vtable dat_14110fda8, 0x10 bytes): one cast
// member of an event demo scene, held by its QML event-cast id. While bound,
// the cast's demo flag (bit 0x200 at +0x2fc) is set. GUESS: names.
class EventDemoActor {
public:
    EventDemoActor();                               // 0x1407e8ac0
    virtual ~EventDemoActor();                      // 0x1407e8b10, deleting 0x1407e8b60

    int GetMotion();           // 0x1407e8bc0: -1 when no cast is bound
    int IsReady(int motion);   // 0x1407e8bf0
    void Bind(int cast);       // 0x1407e8c60
    void Release();            // 0x1407e8cb0

private:
    inline void Unbind();

    int m_cast08;
};

}  // namespace EDemo
}  // namespace Quest
}  // namespace Game
}  // namespace XG
