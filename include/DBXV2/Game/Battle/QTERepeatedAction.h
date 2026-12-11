#pragma once
#include "Game/Battle/QTEInputActionBase.h"

namespace XG { namespace Game { namespace Battle {

// RTTI .?AUQTERepeatedActionDesc: vtable dat_140f950c8 (only the deleting
// destructor, ICF 0x14022f5f0). The factory 0x140230d00 keeps it in a
// 0x20-byte stack slot.
struct QTERepeatedActionDesc : QTEInputActionDescBase {
    explicit QTERepeatedActionDesc(const QTEActionParam& param);  // 0x1402305a0
    ~QTERepeatedActionDesc() override {}
    int m_count18;  // from param +0x30
};

// RTTI .?AVQTERepeatedAction : QTEInputActionBase : QTEActionBase; vtable
// dat_140f950d8. The factory 0x140230d00 allocates 0x28 bytes. Own slots:
// [0] ??_G, [3] vf03; slot 4 (0x14022f630) and slot 9 (ICF 0x14001fa10,
// returns 1) are shared ICF bodies left unassigned.
class QTERepeatedAction : public QTEInputActionBase {
public:
    explicit QTERepeatedAction(const QTERepeatedActionDesc& desc);  // 0x140230560
    ~QTERepeatedAction() override {}                                // inlined in ??_G 0x1402305e0
    void vf03(float elapsed) override;                              // 0x140230630
    void vf04(const QTETakeOverInputParamBase* param) override;     // ICF 0x14022f630
    int GetType() const override;                                   // ICF 0x14001fa10: 1

private:
    int m_required20;  // presses needed (desc +0x18)
    int m_count24;     // presses so far
};
static_assert(sizeof(QTERepeatedAction) == 0x28, "factory allocation");

}}}  // namespace XG::Game::Battle
