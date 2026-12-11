#pragma once
#include "Game/Battle/QTEInputActionBase.h"

namespace XG { namespace Game { namespace Battle {

// RTTI .?AUQTEReleaseActionDesc: vtable dat_140f95030 (only the deleting
// destructor, ICF 0x14022f5f0). The factory 0x140230ca0 keeps it in a
// 0x20-byte stack slot.
struct QTEReleaseActionDesc : QTEInputActionDescBase {
    explicit QTEReleaseActionDesc(const QTEActionParam& param);  // 0x140230490
    ~QTEReleaseActionDesc() override {}
    int m_value18;
};

// RTTI .?AVQTEReleaseAction : QTEInputActionBase : QTEActionBase; vtable
// dat_140f95040. The factory 0x140230ca0 allocates 0x20 bytes. Own slots:
// [0] ??_G, [3] vf03; slot 4 (0x14022f630) and slot 9 (ICF 0x140088f10,
// returns 3) are shared ICF bodies left unassigned.
class QTEReleaseAction : public QTEInputActionBase {
public:
    explicit QTEReleaseAction(const QTEReleaseActionDesc& desc);  // 0x140230460
    ~QTEReleaseAction() override {}                               // inlined in ??_G 0x1402304c0
    void vf03(float elapsed) override;                            // 0x140230510
    void vf04(const QTETakeOverInputParamBase* param) override;   // ICF 0x14022f630
    int GetType() const override;                                 // ICF 0x140088f10: 3
};
static_assert(sizeof(QTEReleaseAction) == 0x20, "factory allocation");

}}}  // namespace XG::Game::Battle
