#pragma once
#include "Game/Battle/QTEActionBase.h"
#include <functional>
#include <vector>

namespace XG { namespace Game { namespace Battle {

// GUESS: names. QTE battle HUD view (QTEBtlHud methods and forwarders into
// its sub-objects).
struct QTEHudInfo;
class QTEBtlHud {
public:
    void SetLayout(int layout);           // sub_1401f17b0
    void Hide();                          // sub_1401f19b0
    void ShowPrompt();                    // sub_1401f19d0
    void Pulse();                         // sub_1401f1a00: +0x728
    void SetGauge(float value);           // sub_1401f1a10: +0x700
    void SetTime(float time);             // sub_1401f1a20: +0x698
    void SetResult(int result);           // sub_1401f1a30: +0x7e0
    void Show(const QTEHudInfo& info);    // sub_1401f1fe0
    int GetMode() const;                  // ICF 0x1400431e0: +0x14
};
// Battle system (dat_1415681c0) +0x4a58, then +0x22dc0; null when absent.
QTEBtlHud* sub_1402306f0();

// RTTI .?AUQTEInputActionDescBase: vtable dat_140f94d30 (slot 0 _purecall),
// constructor 0x14022f8e0, destructor 0x14022f9e0.
struct QTEInputActionDescBase : QTEActionDescBase {
    explicit QTEInputActionDescBase(const QTEActionParam& param);  // 0x14022f8e0
    ~QTEInputActionDescBase() override = 0;                        // 0x14022f9e0
    int m_index10;    // from param +0x04
    int m_buttons14;  // from param +0x0c
};

// RTTI .?AUQTETakeOverInputParamBase : QTETakeOverParamBase: vtable
// dat_140f94d40 ([0] _purecall, [1] inherited GetType). Constructor
// 0x14022f920, destructor 0x14022f9f0.
struct QTETakeOverInputParamBase : QTETakeOverParamBase {
    QTETakeOverInputParamBase();                     // 0x14022f920
    ~QTETakeOverInputParamBase() override = 0;       // 0x14022f9f0
};

// RTTI .?AVQTEInputActionBase: vtable dat_140f94d58, constructor 0x14022f8a0,
// destructor 0x14022f9d0. Overrides GetState (+0x10, ICF 0x1400433d0) and
// IsType (0x14022fef0). The input checks build a two-entry list of
// std::function<int()> predicates and evaluate entry m_index14 (or the one
// passed in).
class QTEInputActionBase : public QTEActionBase {
public:
    explicit QTEInputActionBase(const QTEInputActionDescBase& desc);  // 0x14022f8a0
    ~QTEInputActionBase() override;                                   // 0x14022f9d0
    int GetState() const override;                                    // ICF 0x1400433d0
    int IsType(int type) override;                                    // 0x14022fef0

protected:
    unsigned int GetTriggerBits();  // 0x14022fa50: pad/mouse/keyboard triggers
    unsigned int GetHoldBits();     // 0x14022fb10: held buttons & m_buttons18
    int CheckHold(int index);       // 0x14022fbd0 (GUESS name)
    int CheckRepeat(int index);     // 0x14022fcb0 (GUESS name)
    int Evaluate(std::vector<std::function<int()> > checks, int index);  // 0x14022fd90
    int CheckInput(int index);      // 0x14022fe10 (GUESS name)

    int m_state10;           // 0 running, 1 cleared
    int m_index14;           // default check index (desc +0x10)
    unsigned int m_buttons18;  // button mask (desc +0x14)
};

}}}  // namespace XG::Game::Battle
