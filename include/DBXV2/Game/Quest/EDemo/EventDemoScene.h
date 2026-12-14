#pragma once

#include <string>

namespace XG {
namespace Game {
namespace Quest {
namespace EDemo {

// RTTI EDemo::EventDemoScene (vtable dat_14110fe30, 0x148 bytes): an event
// demo's cast of 14 actors (+0x08, stride 0x10), its talk (+0xe8), the setup
// values Setup stores and a name (+0x128). Declared here for EventDemo, which
// embeds one; the methods belong to the scene's own unit. GUESS: names.
class EventDemoScene {
public:
    EventDemoScene();           // 0x1407e8ce0
    virtual ~EventDemoScene();  // 0x1407e8d80, deleting 0x1407e8de0

    int Play();                                        // 0x1407e8e60
    void SetActorMotion(int actor, int motion);        // 0x1407e9020
    void Setup(int a, int b, int gate, int d, float e, const char* name);  // 0x1407e9070
    void SetTalk(int a, int b, int c, int d, int e, int f);               // 0x1407e90f0
    void SetTalkId(int id);                            // 0x1407e9130
    void Reset();                                      // 0x1407e9140

    unsigned char m_unknown008[0x114 - 0x8];
    int m_value114;  // +0x114: negative while no setup is loaded
    unsigned char m_unknown118[0x128 - 0x118];
    std::string m_name128;
};

}  // namespace EDemo
}  // namespace Quest
}  // namespace Game
}  // namespace XG
