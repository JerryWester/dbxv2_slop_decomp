#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG {
namespace Game {
namespace Menu {
// Allocation view: RTTI places OggyBaseSe as the base and callers (Result,
// TtlBtlHudResult) allocate 0x210 bytes. Members are not recovered.
class PopupGetItem : public OggyBaseSe {
public:
    PopupGetItem();  // sub_1406755d0
    ~PopupGetItem() override;
private:
    unsigned char m_unknown1f0[0x20];
};
static_assert(sizeof(PopupGetItem) == 0x210, "observed popup allocation");
}  // namespace Menu
}  // namespace Game
}  // namespace XG
