#pragma once
#include <vector>
#include "Game/Quest/QuestCateInterface.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Cate {

// RTTI QuestHighLevelCategory (vtable dat_14110a9e8; base
// QuestCateInterface; derived QuestRaidCategory and QuestRaidWCategory). The
// category of the high-level (raid boss) quests: it keeps the boss casts,
// tracks which boss the local team is fighting and scales the other casts
// by their level gap to each boss. GUESS: names past the RTTI.
class QuestHighLevelCategory : public QuestCateInterface {
public:
    explicit QuestHighLevelCategory(int type);  // 0x1407c4ea0
    ~QuestHighLevelCategory() override;         // 0x1407c4ed0

    void vf03(void* owner, QuestCast* cast) override;  // 0x1407c5320: add a boss
    void vf05() override;                              // 0x1407c53e0
    void vf06(float delta) override;                   // 0x1407c53f0
    void vf14() override;                              // 0x1407c4c00 (shared): set quest flag 8
    virtual int IsBoss(int id);                        // [18] 0x1407c5120
    virtual int GetFirstBoss();                        // [19] 0x1407c5100
    virtual int vf20() { return 0; }                   // [20] 0x140411670 (shared)
    virtual int IsBossShooting();                      // [21] 0x1407c51d0: its large shot is out and has not hit it
    virtual void FocusBoss();                          // [22] 0x1407c5270: when the shot comes out
    virtual void UpdateTarget();                       // [23] 0x1407c4f70

protected:
    void ScaleCastsToBosses();  // 0x1407c54a0
    int IsShotOut() const { return m_state08.m_isShotOut; }

    // The state of the large shot of the boss is in m_state08 of the interface.
    std::vector<int> m_bosses18;  // +0x18: the bosses' cast indices
    int m_target30;               // +0x30: the targeted boss's id, or -1
};

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
