#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <cstddef>
#include "XG/Monitor.h"
#include <vector>

namespace XG {
namespace Eva {
class EmDrawContext;
}

namespace Game {
namespace Quest {

class BattleTalkSlotObj {
public:
    virtual ~BattleTalkSlotObj();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();  // +0x28
};

class BattleTalkPanel {
public:
    virtual ~BattleTalkPanel();
};

class QuestBattleTalk : public Menu::OggyBaseSe {
public:
    virtual ~QuestBattleTalk();
    void vf02(void* job) override;
    void vf03() override;
    void vf04() override;
    void vf09(float elapsed) override;
    virtual void vf11(Eva::EmDrawContext* ctx) override;

private:
    // Access view for the two evidenced fields used by this TU. It adds no
    // storage and does not depend on the legacy BaseSe byte-array extent.
    // Complete inherited layout and remaining field ownership stay unresolved.
    struct AccessView {
        BattleTalkSlotObj* slot;
        unsigned char unknown08[0x18];
        BattleTalkPanel* panel;
    };
    static_assert(offsetof(AccessView, panel) == 0x20, "panel at +0x210");
    static_assert(sizeof(AccessView) == 0x28, "bounded field access view");
    AccessView& AccessFields() {
        return *reinterpret_cast<AccessView*>(
            reinterpret_cast<unsigned char*>(this) + 0x1f0);
    }

    unsigned char m_unknown1f0[0x58]; // 0x1f0..0x247, includes accessed slot/panel
    std::vector<int> m_vec248;       // 0x248..0x25f
    std::vector<void*> m_vec260;     // 0x260..0x277
    std::vector<int> m_vec278;       // 0x278..0x28f
    unsigned char m_pad290[0x08];    // 0x290..0x297
    Monitor m_monitor;               // 0x298..0x2bf
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
