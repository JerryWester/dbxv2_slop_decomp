#pragma once

#include "Game/Quest/EDemo/EventDemoScene.h"

namespace XG {
namespace Game {
namespace Quest {

// RTTI EventDemo (vtable dat_14110fd48): runs one event demo scene, locking
// an area-change gate while it plays. GUESS: names.
class EventDemo {
public:
    EventDemo();  // 0x1407e8790
    virtual ~EventDemo() {  // inlined into the deleting destructor 0x1407e8820
        Clear();
    }

    void Start(int lock, int force);                 // 0x1407e88c0
    void SetActorMotion(int actor, int motion);      // 0x1407e8970
    // point: where on the map the scene plays, the number of a map object:
    // TRESPASS_n, from 1000 on MSTSPASS_(n - 1000), -1 none. The same rule as
    // in BattleEventCamera_Point.
    void Setup(int demo, int id, int gate, int point, float speed, const char* name);  // 0x1407e8980
    // All callers give a seventh number, 0; the scene does not read it.
    void SetTalk(int cast, int kind, int talk, int voice, int time, int wait, int unused);  // 0x1407e89a0
    void SetTalkId(int id);                          // 0x1407e89b0
    void Stop();                                     // 0x1407e89c0
    void Update();                                   // 0x1407e8a20
    int IsActive() { return m_active08; }

private:
    inline void Unlock();
    inline void Clear();
    inline void Finish();

    int m_active08;
    int m_locked0c;
    int m_gate10;
    EDemo::EventDemoScene m_scene18;
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
