#pragma once

#include "Game/Quest/QuestStyleInterface.h"
#include "Game/Battle/AllstarHUD.h"
#include "Game/Battle/AllstarBuffSetting.h"

namespace XG {
namespace Game {


namespace Quest {
namespace Style {

// The All-Star battle quest style (vtable 0x141113f88, type 7). It loads the
// All-Star sound sheet, the buff settings and the All-Star HUD, and counts
// events the battle reports to it.
class StyleAllstarBattle : public QuestStyleInterface {
public:
    StyleAllstarBattle();
    ~StyleAllstarBattle() override;
    int vf01() override;    // settings loaded
    void vf02() override;   // request the settings file
    void Update(float dt) override;  // forwards to the HUD
    int GetType() override { return 7; }

    void ResetHUD();        // 0x14081bca0
    void IncrementCount24();  // 0x14081bc40
    void IncrementCount28();  // 0x14081bc50

private:
    Battle::AllstarBuffSetting* m_setting10 = nullptr;
    Battle::AllstarHUD* m_hud18 = nullptr;
    int m_count20 = 0;
    int m_count24 = 0;
    int m_count28 = 0;
};

}  // namespace Style
}  // namespace Quest
}  // namespace Game
}  // namespace XG
