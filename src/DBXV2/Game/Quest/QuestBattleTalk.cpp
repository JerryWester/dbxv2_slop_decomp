#include "XG/Heap.h"
#include "Game/Quest/QuestBattleTalk.h"
#include "Eva/EmDrawContext.h"

namespace XG {
namespace Game {
namespace Quest {

class RenderOverlayMgr {
public:
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03();
    virtual void vf04(); virtual void vf05(); virtual void vf06(); virtual void vf07();
    virtual void vf08(); virtual void vf09(); virtual void vf10(); virtual void vf11();
    virtual void vf12(); virtual void vf13(); virtual void vf14(); virtual void vf15();
    virtual void vf16(); virtual void vf17(); virtual void vf18(); virtual void vf19();
    virtual void vf20(); virtual void vf21(); virtual void vf22(); virtual void vf23();
    virtual void vf24(); virtual void vf25(); virtual void vf26(); virtual void vf27();
    virtual void vf28(); virtual void vf29(); virtual void vf30(); virtual void vf31();
    virtual void vf32(); virtual void vf33(); virtual void vf34(); virtual void vf35();
    virtual void BeginOverlay(const GE::DeviceWin32Dx11* dev);  // [36] +0x120
    virtual void EndOverlay(const GE::DeviceWin32Dx11* dev);    // [37] +0x128
};

extern "C" RenderOverlayMgr* sub_140790710();
extern "C" void sub_1407be9a0(BattleTalkPanel* panel, Eva::EmDrawContext* ctx);

QuestBattleTalk::~QuestBattleTalk() {
    Common::OggyBase::vf04();
    BattleTalkPanel*& panel = *reinterpret_cast<BattleTalkPanel**>(m_se_pad + 0x38);
    if (panel) {
        delete panel;
        panel = nullptr;
    }
    BattleTalkSlotObj*& slot = *reinterpret_cast<BattleTalkSlotObj**>(m_se_pad + 0x18);
    if (slot) {
        slot->vf05();
        m_list08.remove(slot);
        slot = nullptr;
    }
    m_vec248.clear();
    m_vec260.clear();
    m_vec278.clear();
}

void QuestBattleTalk::vf11(Eva::EmDrawContext* ctx) {
    Menu::OggyBase::vf11(ctx);
    sub_140790710()->BeginOverlay(ctx->GetGeDevice());
    BattleTalkPanel* panel = *reinterpret_cast<BattleTalkPanel**>(m_se_pad + 0x38);
    sub_1407be9a0(panel, ctx);
    sub_140790710()->EndOverlay(ctx->GetGeDevice());
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
