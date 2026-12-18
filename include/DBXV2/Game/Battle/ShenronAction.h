#pragma once
#include "Game/Battle/MobAction.h"
#include "Game/Battle/ShenronObserver.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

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
static_assert(sizeof(ShenronAction) == 0x410, "ShenronAction size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
