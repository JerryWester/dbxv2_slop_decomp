#pragma once

#include "Game/Quest/QuestStyleInterface.h"

namespace XG {
namespace Game {
namespace Battle {

// Battle-side All-Star objects; only the members the quest style uses.
class AllstarHUD {  // 0x480 bytes, vtable with ??_G at 0x14008f450
public:
    AllstarHUD();  // 0x14008f280
    virtual ~AllstarHUD();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09(float elapsed);  // 0x14008fe50

private:
    unsigned char m_data08[0x480 - 0x8];
};

// Loader for data/system/allstar_buff_setting.abf (0x40 bytes; name assumed).
class AllstarBuffSetting {
public:
    AllstarBuffSetting();   // sub_1400913b0
    ~AllstarBuffSetting();  // sub_140091520
    int IsLoaded();         // sub_1400919f0
    void Load();            // sub_140091a00

private:
    unsigned char m_data00[0x40];
};

}  // namespace Battle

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
