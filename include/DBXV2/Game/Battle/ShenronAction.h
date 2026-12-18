#pragma once
#include "Game/Battle/ShenronObserver.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

// Minimal caller ABI view for MobAction (0x3f0 bytes, 43 virtual slots [0]..[42],
// non-virtual destructor at 0x1400edbe0, constructor at 0x1400ed660).
// GUESS: slot placeholders and opaque payload.
class MobAction {
public:
    MobAction();   // 0x1400ed660
    ~MobAction();  // 0x1400edbe0

#define XG_MA_SLOT(n) virtual void vf##n();
    XG_MA_SLOT(00) XG_MA_SLOT(01) XG_MA_SLOT(02) XG_MA_SLOT(03) XG_MA_SLOT(04)
    XG_MA_SLOT(05) XG_MA_SLOT(06) XG_MA_SLOT(07) XG_MA_SLOT(08) XG_MA_SLOT(09)
    XG_MA_SLOT(10) XG_MA_SLOT(11) XG_MA_SLOT(12) XG_MA_SLOT(13) XG_MA_SLOT(14)
    XG_MA_SLOT(15) XG_MA_SLOT(16) XG_MA_SLOT(17) XG_MA_SLOT(18) XG_MA_SLOT(19)
    XG_MA_SLOT(20) XG_MA_SLOT(21) XG_MA_SLOT(22) XG_MA_SLOT(23) XG_MA_SLOT(24)
    XG_MA_SLOT(25) XG_MA_SLOT(26) XG_MA_SLOT(27) XG_MA_SLOT(28) XG_MA_SLOT(29)
    XG_MA_SLOT(30) XG_MA_SLOT(31) XG_MA_SLOT(32) XG_MA_SLOT(33) XG_MA_SLOT(34)
    XG_MA_SLOT(35) XG_MA_SLOT(36) XG_MA_SLOT(37) XG_MA_SLOT(38) XG_MA_SLOT(39)
    XG_MA_SLOT(40) XG_MA_SLOT(41) XG_MA_SLOT(42)
#undef XG_MA_SLOT

    unsigned char m_mobActionPad08[0x3e8];
};
static_assert(sizeof(MobAction) == 0x3f0, "MobAction size");

// Struct ('U' in MSVC RTTI) passed to ShenronSubject<ShenronActionCommand>::Notify.
// GUESS: member name.
struct ShenronActionCommand {
    int m_type00;  // 0 = started (vf44), 1 = ended (vf45)
};

// RTTI ShenronActionSubject (vtable 0x140f969b0, base ShenronSubject<ShenronActionCommand>, 0x48 bytes).
class ShenronActionSubject : public ShenronSubject<ShenronActionCommand> {
public:
    ShenronActionSubject() : ShenronSubject<ShenronActionCommand>() {}
};
static_assert(sizeof(ShenronActionSubject) == 0x48, "ShenronActionSubject size");

// RTTI ShenronAction (vtable 0x140f96820, base MobAction, 47 vtable slots, 0x408 bytes):
// base action class for Shenron battle actions (subclassed by ShenronAnimationAction
// and ShenronSkillAction).
// GUESS: method and member names.
class ShenronAction : public MobAction {
public:
    explicit ShenronAction(int unk3f8);        // 0x140240eb0
    virtual ~ShenronAction();                  // [43] +0x158, 0x1402410b0 (deleting 0x140241140)
    virtual int vf44();                        // [44] +0x160, 0x1402411f0
    virtual void vf45();                       // [45] +0x168, 0x1402411b0
    virtual void vf46() {}                     // [46] +0x170, 0x14001f580

    unsigned short GetActionId(unsigned short offset) const;  // 0x140241230

protected:
    ShenronActionSubject* m_subject3f0;        // +0x3f0
    int m_unk3f8;                              // +0x3f8
    int m_state3fc;                            // +0x3fc
    int m_unk400;                              // +0x400
};
static_assert(sizeof(ShenronAction) == 0x408, "ShenronAction size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
