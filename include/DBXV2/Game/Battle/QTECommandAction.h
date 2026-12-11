#pragma once
#include "Game/Battle/QTEInputActionBase.h"

namespace XG { namespace Game { namespace Battle {

// RTTI .?AUQTECommandActionDesc: vtable dat_140f94b30 (only the deleting
// destructor, ICF 0x14022f5f0). No own fields: the factory 0x140230be0 keeps
// it in a 0x18-byte stack slot.
struct QTECommandActionDesc : QTEInputActionDescBase {
    explicit QTECommandActionDesc(const QTEActionParam& param);  // 0x14022f560
    ~QTECommandActionDesc() override {}
};

// RTTI .?AVQTECommandAction : QTEInputActionBase : QTEActionBase; vtable
// dat_140f94b40. The factory 0x140230be0 allocates 0x28 bytes. Own slots:
// [0] ??_G, [3] vf03; slot 4 (0x14022f630) and slot 9 (ICF 0x14001f590,
// returns 0) are shared ICF bodies left unassigned.
class QTECommandAction : public QTEInputActionBase {
public:
    explicit QTECommandAction(const QTECommandActionDesc& desc);  // 0x14022f530
    ~QTECommandAction() override {}                               // inlined in ??_G 0x14022f5a0
    void vf03(float elapsed) override;                            // 0x14022f640
    void vf04(const QTETakeOverParamBase* param) override;        // ICF 0x14022f630
    int GetType() const override;                                 // ICF 0x14001f590: 0

private:
    int m_started20;                  // set once CheckInput first succeeds
    unsigned char m_unknown24[0x04];  // not accessed by this class
};
static_assert(sizeof(QTECommandAction) == 0x28, "factory allocation");

}}}  // namespace XG::Game::Battle
