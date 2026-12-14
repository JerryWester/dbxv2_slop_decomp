#pragma once
#include "Game/Quest/QuestCateInterface.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Cate {

// RTTI QuestSubjugationRaidCategory (vtable dat_14110b2f8; base
// QuestCateInterface). The category of the subjugation raids: at the end of a
// raid it reports how many of each cast's targets were defeated.
// GUESS: names.
class QuestSubjugationRaidCategory : public QuestCateInterface {
public:
    // GUESS: names. The defeat count reported for one cast.
    struct Defeat {
        Defeat() : m_active(0), m_id(-1), m_count(0) {}

        int m_active;
        long long m_id;
        unsigned int m_count;
    };

    explicit QuestSubjugationRaidCategory(int type);  // 0x1407c8290

    void vf02() override;  // 0x1407c83e0
    void vf14() override;  // 0x1407c8420: report the defeats

protected:
    Defeat m_defeats18[14];  // +0x18
};

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
