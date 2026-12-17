#pragma once
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

struct ShenronActionParam;

// Minimal virtual ABI view for ShenronAction (destructor at vtable slot 43 / +0x158).
// GUESS: slot placeholders and class layout.
class ShenronAction {
public:
#define XG_SA_SLOT(n) virtual void vf##n() = 0;
    XG_SA_SLOT(00) XG_SA_SLOT(01) XG_SA_SLOT(02) XG_SA_SLOT(03) XG_SA_SLOT(04)
    XG_SA_SLOT(05) XG_SA_SLOT(06) XG_SA_SLOT(07) XG_SA_SLOT(08) XG_SA_SLOT(09)
    XG_SA_SLOT(10) XG_SA_SLOT(11) XG_SA_SLOT(12) XG_SA_SLOT(13) XG_SA_SLOT(14)
    XG_SA_SLOT(15) XG_SA_SLOT(16) XG_SA_SLOT(17) XG_SA_SLOT(18) XG_SA_SLOT(19)
    XG_SA_SLOT(20) XG_SA_SLOT(21) XG_SA_SLOT(22) XG_SA_SLOT(23) XG_SA_SLOT(24)
    XG_SA_SLOT(25) XG_SA_SLOT(26) XG_SA_SLOT(27) XG_SA_SLOT(28) XG_SA_SLOT(29)
    XG_SA_SLOT(30) XG_SA_SLOT(31) XG_SA_SLOT(32) XG_SA_SLOT(33) XG_SA_SLOT(34)
    XG_SA_SLOT(35) XG_SA_SLOT(36) XG_SA_SLOT(37) XG_SA_SLOT(38) XG_SA_SLOT(39)
    XG_SA_SLOT(40) XG_SA_SLOT(41) XG_SA_SLOT(42)
#undef XG_SA_SLOT
    virtual ~ShenronAction() {}  // [43] (+0x158)
};

// RTTI ShenronActionCreator (vtable 0x140f96a48, 2 slots, 0x08 bytes):
// base creator for Shenron battle actions (subclassed by ShenronAnimActionCreator
// and ShenronSkillActionCreator).
// GUESS: Create method name.
class ShenronActionCreator {
public:
    virtual ~ShenronActionCreator() {}  // 0x1402416c0 (deleting 0x1402416d0)
    virtual ShenronAction* Create(const ShenronActionParam* param) { return nullptr; }
};
static_assert(sizeof(ShenronActionCreator) == 0x08, "ShenronActionCreator size");

// RTTI ShenronAnimActionCreator (vtable 0x140f96c30, base ShenronActionCreator).
// Implemented in its own TU (0x140241830..).
class ShenronAnimActionCreator : public ShenronActionCreator {
public:
    ShenronAnimActionCreator();                                      // 0x1402418e0
    ShenronAction* Create(const ShenronActionParam* param) override; // 0x140241940
};
static_assert(sizeof(ShenronAnimActionCreator) == 0x08, "ShenronAnimActionCreator size");

// RTTI ShenronSkillActionCreator (vtable 0x140f96e18, base ShenronActionCreator).
// Implemented in its own TU (0x140242a30..).
class ShenronSkillActionCreator : public ShenronActionCreator {
public:
    ShenronSkillActionCreator();                                      // 0x140242a30
    ShenronAction* Create(const ShenronActionParam* param) override;  // 0x140242b00
};
static_assert(sizeof(ShenronSkillActionCreator) == 0x08, "ShenronSkillActionCreator size");

// RTTI ShenronActionFactory (vtable 0x140f96a38, 1 slot, 0x08 bytes):
// dispatches Shenron action creation by type (0 = skill, 1 = anim).
// GUESS: Create method name.
class ShenronActionFactory {
public:
    ShenronActionFactory();                 // 0x1402416b0
    virtual ~ShenronActionFactory() = default;  // deleting 0x140241710

    ShenronAction* Create(signed char type, const ShenronActionParam* param);  // 0x140241740
};
static_assert(sizeof(ShenronActionFactory) == 0x08, "ShenronActionFactory size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
