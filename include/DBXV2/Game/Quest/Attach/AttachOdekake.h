#pragma once
#include "Game/Quest/Attach/AttachRoll.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Attach {

// RTTI AttachOdekake (vtable dat_14110c050). Adds nothing to AttachRoll;
// every slot is the base default.
class AttachOdekake : public AttachRoll {
public:
    AttachOdekake();  // 0x1407cefd0 (called by the factory sub_1407e1bd0)
    ~AttachOdekake() override {}
};

}  // namespace Attach
}  // namespace Quest
}  // namespace Game
}  // namespace XG
