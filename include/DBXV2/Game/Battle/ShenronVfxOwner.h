#pragma once

#include "Game/Common/Chara.h"
#include "Game/Vfx/IVfxOwner.h"

namespace XG {
namespace Game {
namespace Battle {

// RTTI ShenronVfxOwner (vtable dat_14110a1d0, 0x10 bytes): anchors the
// Shenron effects to a chara. QuestShenronObject owns one and points it at its
// NPC model's chara. Every member is inline, so the class is emitted where it
// is used; besides the destructor its overrides (slots 0-4, 6-11, 14-17) fold
// with identical functions at 0x14024b590-0x14024b8e0 and are not recovered
// here.
// GUESS: member name.
class ShenronVfxOwner : public Vfx::IVfxOwner {
public:
    ShenronVfxOwner() : m_chara08(nullptr) {}
    ~ShenronVfxOwner() override {}  // [5]; deleting 0x1407c2d90

    Common::IChara* m_chara08;  // +0x08
};
static_assert(sizeof(ShenronVfxOwner) == 0x10, "operator new size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
