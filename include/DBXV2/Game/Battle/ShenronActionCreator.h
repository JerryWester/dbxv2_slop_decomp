#pragma once
#include "Game/Battle/ShenronAction.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

struct ShenronActionParam;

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
