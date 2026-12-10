#pragma once
#include "ao/SysMsg.h"
#include "Game/Battle/CharacterFileTable.h"
#include "Eva/EmRandom.h"
#include "XG/Monitor.h"
#include <vector>

namespace XG {
namespace Game {
namespace Battle {

class StageTalkOwned128 {
public:
    virtual ~StageTalkOwned128();
};

class StageTalkSlot68 {
public:
    ~StageTalkSlot68();  // sub_1401902c0
    unsigned char data[0x18];
};

class StageTalkEvent {
public:
    struct Entry12 {
        unsigned char data[0x0c];
    };

    virtual ~StageTalkEvent();

private:
    ao::CSysMsgListenerList m_listeners;  // 0x008..0x01f
    unsigned char m_pad20[0x10];          // 0x020..0x02f
    CharacterFileTable* m_char_files;     // 0x030
    void* m_effect;                       // 0x038
    Eva::EmRandom m_random;               // 0x040..0x04f
    unsigned char m_pad50[0x18];          // 0x050..0x067
    StageTalkSlot68 m_slots[6];           // 0x068..0x0f7 (6 * 0x18 = 0x90)
    unsigned char m_padf8[0x18];          // 0x0f8..0x10f
    std::vector<Entry12> m_vec110;        // 0x110..0x127
    StageTalkOwned128* m_unk128;          // 0x128
    unsigned char m_pad130[0x18];         // 0x130..0x147
    Monitor m_monitor;                    // 0x148..0x16f
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
