#pragma once
#include "XG/Monitor.h"
#include <vector>

namespace XG {
namespace Game {
namespace Quest {

class QuestAutoTalk {
public:
    struct Entry52 {
        unsigned char data[0x34];
    };

    struct Entry20 {
        unsigned char data[0x14];
    };

    typedef void (QuestAutoTalk::*StateFunc)();

    QuestAutoTalk();
    virtual ~QuestAutoTalk();

    // GUESS: names.
    void Load();    // 0x1407b4190 reads the conditions of the quest
    void Update();  // 0x1407b44c0
    void Clear();   // 0x1401d9360 (folded with HudMessageObserver::ClearRequests)

private:
    void stateFunc0();  // 0x1407b47a0
    void stateFunc1();  // 0x1407b4bc0
    void stateFunc2();  // 0x1407b4fd0
    void stateFunc3();  // 0x1407b47b0

    std::vector<Entry52> m_vec08;  // 0x08..0x1f
    std::vector<Entry20> m_vec20;  // 0x20..0x37
    StateFunc m_funcs[4];          // 0x38..0x57
    int m_unk58;                   // 0x58
    Monitor m_monitor;             // 0x60..0x87
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
