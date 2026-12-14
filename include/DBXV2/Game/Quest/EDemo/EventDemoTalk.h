#pragma once

namespace XG {
namespace Game {
namespace Quest {
namespace EDemo {

// RTTI EDemo::EventDemoTalk (vtable dat_14110fe70, 0x28 bytes): the line an
// event demo scene has its speaker say, either through the quest's talk
// manager (kind 1) or as a plain message (kind 0). GUESS: names.
class EventDemoTalk {
public:
    EventDemoTalk();           // 0x1407e91e0
    virtual ~EventDemoTalk();  // 0x1407e9220, deleting 0x1407e9260

    void SetMessage(int message);  // 0x1407e92c0
    void Set(int cast, int kind, int talk, int voice, int time, int wait, int enable);  // 0x1407e92d0
    void Update();                 // 0x1407e9310
    void Reset();                  // 0x1407e9470

private:
    inline void Clear();

    int m_cast08;
    int m_kind0c;
    int m_message10;
    int m_talk14;
    int m_time18;
    int m_voice1c;
    int m_wait20;
    int m_enable24;
};

}  // namespace EDemo
}  // namespace Quest
}  // namespace Game
}  // namespace XG
