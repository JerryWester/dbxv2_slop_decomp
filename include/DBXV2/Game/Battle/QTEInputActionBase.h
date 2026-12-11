#pragma once

namespace XG { namespace Game { namespace Battle {

// GUESS: names. Source record copied by the QTE action descriptors
// (QTEActionDescBase reads +0x40, QTEInputActionDescBase +0x04/+0x0c,
// QTERepeatedActionDesc +0x30). Other bytes stay opaque.
struct QTEActionParam {
    unsigned char m_unknown00[0x04];
    int m_value04;
    unsigned char m_unknown08[0x04];
    int m_value0c;
    unsigned char m_unknown10[0x20];
    int m_repeat30;
    unsigned char m_unknown34[0x0c];
    int m_value40;
};
struct QTETakeOverInputParamBase;

// GUESS: names. QTE battle HUD view (forwarders into its +0x700/+0x728
// sub-objects).
class QTEBtlHud {
public:
    void Pulse();                // sub_1401f1a00: +0x728
    void SetGauge(float value);  // sub_1401f1a10: +0x700
};
// Battle system (dat_1415681c0) +0x4a58, then +0x22dc0; null when absent.
QTEBtlHud* sub_1402306f0();

// RTTI .?AUQTEActionDescBase: vtable dat_140f94a58, constructor 0x14022f3d0,
// destructor 0x14022f410.
struct QTEActionDescBase {
    explicit QTEActionDescBase(const QTEActionParam& param);  // 0x14022f3d0
    virtual ~QTEActionDescBase();                              // 0x14022f410
    int m_value08;  // from param +0x40
};

// RTTI .?AUQTEInputActionDescBase: vtable dat_140f94d30, constructor
// 0x14022f8e0, destructor 0x14022f9e0.
struct QTEInputActionDescBase : QTEActionDescBase {
    explicit QTEInputActionDescBase(const QTEActionParam& param);  // 0x14022f8e0
    ~QTEInputActionDescBase() override;                            // 0x14022f9e0
    int m_value10;  // from param +0x04
    int m_value14;  // from param +0x0c
};

// RTTI .?AVQTEActionBase: vtable dat_140f94a80 (11 slots), constructor
// 0x14022f3b0, destructor 0x14022f400. GUESS: virtual names; slots 1-4 are
// empty float handlers in the base (ICF 0x14001f580).
class QTEActionBase {
public:
    explicit QTEActionBase(const QTEActionDescBase& desc);  // 0x14022f3b0
    virtual ~QTEActionBase();                               // 0x14022f400
    virtual void vf01(float elapsed);                       // ICF 0x14001f580
    virtual void vf02(float elapsed);                       // ICF 0x14001f580
    virtual void vf03(float elapsed);                       // ICF 0x14001f580
    virtual void vf04(const QTETakeOverInputParamBase* param);  // ICF 0x14001f580
    virtual int vf05(float elapsed);                        // ICF 0x14001f590: 0
    virtual int GetState() const;                           // ICF 0x14001fa10: 1
    virtual int vf07();                                     // 0x14022f490
    virtual int vf08();                                     // 0x14022f4c0: vf07()
    virtual int GetType() const;                            // ICF 0x140087040
    virtual int vf10(int value);                            // 0x14022f470

protected:
    float m_time08;  // from desc +0x08; vf07 tests <= 0
};

// RTTI .?AVQTEInputActionBase: vtable dat_140f94d58, constructor 0x14022f8a0,
// destructor 0x14022f9d0. Overrides GetState (+0x10, ICF 0x1400433d0) and
// vf10 (0x14022fef0).
class QTEInputActionBase : public QTEActionBase {
public:
    explicit QTEInputActionBase(const QTEInputActionDescBase& desc);  // 0x14022f8a0
    ~QTEInputActionBase() override;                                   // 0x14022f9d0
    int GetState() const override;                                    // ICF 0x1400433d0
    int vf10(int value) override;                                     // 0x14022fef0

protected:
    int CheckRepeat(int pad);  // 0x14022fcb0 (GUESS name)
    int CheckInput(int pad);   // 0x14022fe10 (GUESS name)

    int m_state10;  // 0 running, 1 cleared
    int m_value14;  // from desc +0x10
    int m_value18;  // from desc +0x14
};

}}}  // namespace XG::Game::Battle
