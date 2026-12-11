#pragma once
#include "Game/Battle/QTEActionBase.h"

namespace XG { namespace Game { namespace Battle {

// GUESS: names. QTE battle HUD view (forwarders into its +0x700/+0x728
// sub-objects).
class QTEBtlHud {
public:
    void Pulse();                // sub_1401f1a00: +0x728
    void SetGauge(float value);  // sub_1401f1a10: +0x700
};
// Battle system (dat_1415681c0) +0x4a58, then +0x22dc0; null when absent.
QTEBtlHud* sub_1402306f0();

// RTTI .?AUQTEInputActionDescBase: vtable dat_140f94d30, constructor
// 0x14022f8e0, destructor 0x14022f9e0.
struct QTEInputActionDescBase : QTEActionDescBase {
    explicit QTEInputActionDescBase(const QTEActionParam& param);  // 0x14022f8e0
    ~QTEInputActionDescBase() override;                            // 0x14022f9e0
    int m_value10;  // from param +0x04
    int m_value14;  // from param +0x0c
};

// RTTI .?AVQTEInputActionBase: vtable dat_140f94d58, constructor 0x14022f8a0,
// destructor 0x14022f9d0. Overrides GetState (+0x10, ICF 0x1400433d0) and
// IsType (0x14022fef0).
class QTEInputActionBase : public QTEActionBase {
public:
    explicit QTEInputActionBase(const QTEInputActionDescBase& desc);  // 0x14022f8a0
    ~QTEInputActionBase() override;                                   // 0x14022f9d0
    int GetState() const override;                                    // ICF 0x1400433d0
    int IsType(int type) override;                                    // 0x14022fef0

protected:
    int CheckRepeat(int pad);  // 0x14022fcb0 (GUESS name)
    int CheckInput(int pad);   // 0x14022fe10 (GUESS name)

    int m_state10;  // 0 running, 1 cleared
    int m_value14;  // from desc +0x10
    int m_value18;  // from desc +0x14
};

}}}  // namespace XG::Game::Battle
