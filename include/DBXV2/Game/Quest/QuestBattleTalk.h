#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include "Job/Helper.h"
#include <cstddef>
#include "XG/Monitor.h"
#include <vector>

namespace XG {
namespace Eva {
class EmDrawContext;
}

namespace Game {
namespace Quest {

// GUESS: names. The 0x50-byte talk panel (ctor sub_1407be8b0); all methods
// are external and their meanings unrecovered.
class BattleTalkPanel {
public:
    BattleTalkPanel();
    virtual ~BattleTalkPanel();
    void Reset();          // 0x14001f580 (empty; folded with ICharaState::vf04)
    int IsReady();         // 0x14001fa10 (folded)
    void Update();         // 0x1407bf520
    int IsFinished();      // 0x1407bea90
    void Advance();        // 0x1407beaa0
    int GetResult();       // 0x140046ee0 (folded with ao::CSysMsg::GetResult)
private:
    unsigned char m_opaque08[0x48];
};

class QuestBattleTalk : public Menu::OggyBaseSe {
public:
    QuestBattleTalk();
    virtual ~QuestBattleTalk();
    void vf02(Job::HandlePrefix* job) override;
    void vf03() override;
    void vf04() override;
    void vf09(float elapsed) override;
    virtual void vf11(Eva::EmDrawContext* ctx) override;

private:
    void sub_1407b5410();                 // GUESS: state handlers, external.
    void sub_1407b5800(int first, int second);
    void sub_1407b7d40();

    Job::HandlePrefix* m_job1f0;          // 0x1f0 draw job submitted by vf03
    void* m_unk1f8;
    int m_unk200;
    int m_state204;                       // 0x204 current talk state, -1 idle
    int m_state208;                       // 0x208 previous state
    unsigned char m_pad20c[0x04];
    BattleTalkPanel* m_panel;             // 0x210 owned
    unsigned int m_flags218;
    int m_unk21c;
    int m_unk220;
    int m_unk224;
    int m_unk228;
    int m_unk22c;
    int m_unk230;
    int m_unk234;
    int m_unk238;
    int m_unk23c;
    float m_timer240;
    std::vector<int> m_vec248;       // 0x248..0x25f
    std::vector<void*> m_vec260;     // 0x260..0x277
    std::vector<int> m_vec278;       // 0x278..0x28f
    int m_priority290;               // 0x290 draw priority user
    unsigned char m_pad294[0x04];
    Monitor m_monitor;               // 0x298..0x2bf
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
