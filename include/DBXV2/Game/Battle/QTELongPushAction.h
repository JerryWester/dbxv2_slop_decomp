#pragma once
#include "Game/Battle/QTEInputActionBase.h"

namespace XG { namespace Game { namespace Battle {

// RTTI .?AUQTELongPushActionDesc: vtable dat_140f94f80 (only the deleting
// destructor, ICF 0x14022f5f0). The factory 0x140230c40 keeps it in a stack
// slot.
struct QTELongPushActionDesc : QTEInputActionDescBase {
    explicit QTELongPushActionDesc(const QTEActionParam& param);  // 0x140230230
    ~QTELongPushActionDesc() override {}
    float m_hold18;  // from param +0x34
};

// RTTI .?AUQTETakeOverLongPushParam : QTETakeOverInputParamBase: vtable
// dat_140f94f90 ([0] ??_G 0x1402302c0, [1] GetType ICF 0x140088800: 2).
// Carries the hold time already accumulated to the next long-push action.
struct QTETakeOverLongPushParam : QTETakeOverInputParamBase {
    QTETakeOverLongPushParam() : m_held08(0) {}
    int GetType() const override;  // ICF 0x140088800: 2
    float m_held08;
};

// RTTI .?AVQTELongPushAction : QTEInputActionBase : QTEActionBase; vtable
// dat_140f94fa8. Own slots: [0] ??_G 0x140230270, [3] vf03, [4] vf04,
// [5] CreateTakeOverParam, [8] vf08; slot 9 (ICF 0x140088800: 2) is a
// shared body left unassigned.
class QTELongPushAction : public QTEInputActionBase {
public:
    explicit QTELongPushAction(const QTELongPushActionDesc& desc);  // 0x1402301f0
    ~QTELongPushAction() override {}                                // inlined in ??_G 0x140230270
    void vf03(float elapsed) override;                              // 0x1402303e0
    void vf04(const QTETakeOverParamBase* param) override;          // 0x1402303b0
    QTETakeOverParamBase* CreateTakeOverParam() override;           // 0x140230300
    int vf08() override;                                            // 0x140230370
    int GetType() const override;                                   // ICF 0x140088800: 2

private:
    float m_required20;  // hold time needed (desc +0x18)
    float m_held24;      // hold time so far
};

}}}  // namespace XG::Game::Battle
