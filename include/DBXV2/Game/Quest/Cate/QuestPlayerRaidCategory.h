#pragma once
#include "Game/Quest/QuestCateInterface.h"

namespace XG {
namespace Game {
namespace Quest {

namespace Cate {

// RTTI QuestPlayerRaidCategory (vtable dat_14110ace8; base
// QuestCateInterface). The category of the player raids, where one player
// cast (the "raid boss") fights the others: it scales the other casts'
// stats by their level gap to the boss. QuestPlayerRaidWCategory has the
// same code (the linker folded every slot). GUESS: names past the RTTI.
class QuestPlayerRaidCategory : public QuestCateInterface {
public:
    explicit QuestPlayerRaidCategory(int type);  // 0x1407c5980

    void vf03(void* owner, QuestCast* cast) override;  // 0x1407c5af0: remember the boss
    void vf05() override;                                       // 0x1407c5b20
    virtual int IsBoss(int id);                                 // [18] 0x1407c59a0
    virtual int GetBossIndex() { return m_bossIndex18; }        // [19] 0x14017aae0 (shared)
    virtual int vf20() { return 0; }                            // [20] 0x14001f590 (shared)
    virtual void vf21();                                        // [21] 0x1407c5a40
    virtual void vf22() {}                                      // [22] 0x14001f580 (shared)

protected:
    void ScaleCastsToBoss();  // 0x1407c5b30

    int m_bossIndex18;  // +0x18: the boss's cast index, or -1
};

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
