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
    void Setup(int a, int b, int gate, int d, float e, const char* name);  // 0x1407e8980
    void SetTalk(int a, int b, int c, int d, int e, int f);               // 0x1407e89a0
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
