#pragma once
#include "Game/Battle/ShenronActionCreator.h"

namespace XG {
namespace Game {
namespace Battle {

// Non-polymorphic RAII wrapper owning a ShenronAction* created via
// ShenronActionFactory::Create (0x1402417b0..0x14024182b, 0x08 bytes).
// GUESS: class and member names (no RTTI).
class ShenronActionHolder {
public:
    ShenronActionHolder(signed char type, const ShenronActionParam* param);  // 0x1402417b0
    ~ShenronActionHolder();                                                  // 0x140241800

    ShenronAction* m_action00;
};
static_assert(sizeof(ShenronActionHolder) == 0x08, "ShenronActionHolder size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
