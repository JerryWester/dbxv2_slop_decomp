#pragma once
#include <array>
#include <vector>
#include "XG/Monitor.h"
#include "XG/Singleton.h"

namespace XG {
namespace Game {
namespace Quest {

struct QuestStatsElem40 {
    unsigned int m_data[0x10];  // 0x40 bytes
};

struct QuestStatsElem44 {
    unsigned int m_data[0x11];  // 0x44 bytes
};

struct QuestStatsElemB4 {
    unsigned int m_data[0x2d];  // 0xb4 bytes
};

struct QuestStatsSlot0C {
    int a;
    int b;
    int c;
};

class QuestStats : public Singleton<QuestStats> {
public:
    virtual ~QuestStats();

private:
    XG::Monitor m_monitor;                   // +0x08..+0x2f
    int m_unk30;                             // +0x30
    std::vector<QuestStatsElem40> m_vec38;   // +0x38..+0x4f
    int m_unk50;                             // +0x50
    std::vector<QuestStatsElem44> m_vec58;   // +0x58..+0x6f
    unsigned __int64 m_unk70;                // +0x70
    std::vector<QuestStatsElemB4> m_vec78;   // +0x78..+0x8f
    unsigned char m_pad90[0x0c];             // +0x90..+0x9b
    std::array<QuestStatsSlot0C, 14> m_slots;  // +0x9c..+0x143
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
