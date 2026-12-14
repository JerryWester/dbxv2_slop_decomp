#pragma once
#include "Game/Quest/QuestCateInterface.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Cate {

// RTTI QuestPlayerRaidWCategory (vtable dat_14110adb0; base
// QuestCateInterface). A second player-raid category with exactly the code
// of QuestPlayerRaidCategory: the linker folded every slot into that class's
// functions, so only the constructor is this class's own. GUESS: names.
class QuestPlayerRaidWCategory : public QuestCateInterface {
public:
    explicit QuestPlayerRaidWCategory(int type);  // 0x1407c5d90

    // Folded into the QuestPlayerRaidCategory slots of the same number.
    void vf03(void* owner, QuestCast* cast) override;
    void vf05() override;
    virtual int IsBoss(int id);
    virtual int GetBossIndex() { return m_bossIndex18; }
    virtual int vf20() { return 0; }
    virtual void vf21();
    virtual void vf22() {}

protected:
    int m_bossIndex18;  // +0x18: the boss's cast index, or -1
};

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
