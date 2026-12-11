#pragma once

namespace XG { namespace Game { namespace Battle {

// GUESS: names. Source record copied by the QTE action descriptors
// (QTEActionDescBase reads +0x40, QTEInputActionDescBase +0x04/+0x0c,
// QTERepeatedActionDesc +0x30, QTELongPushActionDesc +0x34). Other bytes stay opaque.
struct QTEActionParam {
    int m_type00;     // factory index: 0 command, 1 repeated, 2 long push, 3 release
    int m_value04;
    unsigned int m_flags08;  // copied to QTEControl +0x04
    int m_value0c;    // raw buttons; QTEControl::Start converts them in place
    unsigned char m_unknown10[0x20];
    int m_repeat30;
    float m_hold34;
    int m_hud38;      // HUD flags (bit 3: show the extra prompt)
    int m_hud3c;      // HUD layout index
    float m_time40;
    float m_time44;
    int m_value48;
};

// RTTI .?AUQTEActionDescBase: vtable dat_140f94a58, whose only slot is
// _purecall (abstract destructor). Constructor 0x14022f3d0, destructor
// 0x14022f410.
struct QTEActionDescBase {
    explicit QTEActionDescBase(const QTEActionParam& param);  // 0x14022f3d0
    virtual ~QTEActionDescBase() = 0;                          // 0x14022f410
    float m_time08;  // from param +0x40
};

// RTTI .?AUQTETakeOverParamBase: vtable dat_140f94a68 ([0] _purecall,
// [1] GetType, ICF 0x140087040: 4). Constructor 0x14022f3f0, destructor
// 0x14022f420.
struct QTETakeOverParamBase {
    QTETakeOverParamBase();                   // 0x14022f3f0
    virtual ~QTETakeOverParamBase() = 0;      // 0x14022f420
    virtual int GetType() const;              // ICF 0x140087040: 4 (none)
};

// RTTI .?AVQTEActionBase: vtable dat_140f94a80 (11 slots), constructor
// 0x14022f3b0, destructor 0x14022f400. GUESS: virtual names; slots 1-4 are
// empty handlers in the base (ICF 0x14001f580).
class QTEActionBase {
public:
    explicit QTEActionBase(const QTEActionDescBase& desc);  // 0x14022f3b0
    virtual ~QTEActionBase();                               // 0x14022f400
    virtual void vf01();                                    // ICF 0x14001f580: start
    virtual void vf02();                                    // ICF 0x14001f580: finish
    virtual void vf03(float elapsed);                       // ICF 0x14001f580
    virtual void vf04(const QTETakeOverParamBase* param);   // ICF 0x14001f580
    virtual QTETakeOverParamBase* CreateTakeOverParam();    // ICF 0x14001f590: nullptr
    virtual int GetState() const;                           // ICF 0x14001fa10: 1
    virtual int IsTimeOver();                               // 0x14022f490
    virtual int vf08();                                     // 0x14022f4c0: IsTimeOver()
    virtual int GetType() const;                            // ICF 0x140087040: 4 (none)
    virtual int IsType(int type);                           // 0x14022f470

    void SetTime(float time);  // ICF 0x14017aaf0 (folded copy of a +0x08 float setter)

protected:
    int CanTakeOver(const QTETakeOverParamBase* param);     // 0x14022f4d0

    float m_time08;  // from desc +0x08
};

}}}  // namespace XG::Game::Battle
