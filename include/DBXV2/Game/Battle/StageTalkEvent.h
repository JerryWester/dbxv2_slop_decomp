#pragma once
#include "Job/Helper.h"
#include "Game/Battle/CharacterFileTable.h"
#include "Eva/EmRandom.h"
#include "XG/Monitor.h"
#include <vector>

namespace XG {
namespace Game {
namespace Battle {

class StageTalkOwned128 {
public:
    StageTalkOwned128();  // sub_1407be8b0 (0x50-byte allocation)
    virtual ~StageTalkOwned128();
    void Start();         // 0x14001f580 (shared empty body)
private:
    unsigned char m_unknown08[0x48];
};

class StageTalkSlot68 {
public:
    StageTalkSlot68();   // sub_14004c200
    ~StageTalkSlot68();  // sub_1401902c0
    unsigned char data[0x18];
};

// As in TrainingEvent, the vptr is stored after the inline Job::Helper list
// construction (0x14018fdb0), so the list prefix is a nonpolymorphic base.
class StageTalkEvent : public Job::Helper {
public:
    struct Entry12 {
        unsigned char data[0x0c];
    };

    explicit StageTalkEvent(int param);
    virtual ~StageTalkEvent();

private:
    void* m_unk20[2];                     // 0x020..0x02f (memset)
    CharacterFileTable* m_char_files;     // 0x030
    void* m_effect;                       // 0x038
    Eva::EmRandom m_random;               // 0x040..0x04f
    int m_flags50[6];                     // 0x050..0x067 (set to 1)
    StageTalkSlot68 m_slots[6];           // 0x068..0x0f7 (6 * 0x18 = 0x90)
    int m_param_f8;                       // 0x0f8
    int m_unkfc;                          // 0x0fc
    float m_talk_time100;                 // 0x100 (from the stage data)
    int m_unk104;                         // 0x104
    int m_unk108;                         // 0x108
    int m_unk10c;                         // 0x10c
    std::vector<Entry12> m_vec110;        // 0x110..0x127
    StageTalkOwned128* m_unk128;          // 0x128
    int m_unk130;                         // 0x130
    float m_unk134;                       // 0x134 (0.5)
    int m_unk138;                         // 0x138
    int m_unk13c;                         // 0x13c
    void* m_unk140;                       // 0x140
    Monitor m_monitor;                    // 0x148..0x16f
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
