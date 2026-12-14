#pragma once

namespace XG {
namespace Game {
namespace Quest {

// RTTI SubjugationRaidInfo (vtable dat_14110b3f0): the subjugation raid that
// QuestServerProc (+0x20) reports. GUESS: names and field meaning.
class SubjugationRaidInfo {
public:
    SubjugationRaidInfo();           // 0x1407c8680
    virtual ~SubjugationRaidInfo() {}  // deleting 0x1407c86b0

    void Set(long long raid, long long boss, int level);  // 0x1407c86f0

private:
    int m_active08 = 0;
    long long m_raid10 = 1;
    long long m_boss18 = 0;
    int m_level20 = 1;
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
