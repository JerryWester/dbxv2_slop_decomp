#pragma once

#include "Game/Quest/EDemo/EventDemoActor.h"
#include "Game/Quest/EDemo/EventDemoTalk.h"

#include <string>

namespace XG {
namespace Game {
namespace Quest {
namespace EDemo {

// RTTI EDemo::EventDemoScene (vtable dat_14110fe30, 0x148 bytes): an event
// demo's cast (one actor per player slot), the line its speaker says, and
// the demo the battle state plays once every actor is ready. GUESS: names.
class EventDemoScene {
public:
    EventDemoScene();           // 0x1407e8ce0
    virtual ~EventDemoScene();  // 0x1407e8d80, deleting 0x1407e8de0

    // Returns 1 when the demo was started (or none is set up), 0 while an
    // actor is not ready yet.
    int Play();                                        // 0x1407e8e60
    // Binds the actor of player slot `actor` to the event cast `cast`.
    void SetActorMotion(int actor, int cast);          // 0x1407e9020
    void Setup(int demo, int id, int motion, int point, float speed, const char* name);  // 0x1407e9070
    void SetTalk(int cast, int kind, int talk, int voice, int time, int wait);  // 0x1407e90f0
    // Sets the talk's message id.
    void SetTalkId(int message);                       // 0x1407e9130
    void Reset();                                      // 0x1407e9140

    EventDemoActor m_actors08[14];
    EventDemoTalk m_talke8;
    int m_demo110;
    int m_value114;  // +0x114: the demo id; negative while no demo is set up
    int m_motion118;
    int m_point11c;  // where on the map, see EventDemo::Setup
    float m_speed120;
    std::string m_name128;
};

}  // namespace EDemo
}  // namespace Quest
}  // namespace Game
}  // namespace XG
