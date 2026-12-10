#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {
// GUESS: nominal argument type. Constructor/setter copy this 16-byte record.
// Callers supply a code address plus object context; callback signature unknown.
struct ItemListArguments {
    // Address-only function-pointer erasure; never call through this type.
    void (*callback_address)();
    void* context;
};
// External allocation view: CSEditItem allocates 0x550 bytes; RTTI identifies
// the BaseSe parent. Remaining members/API and original alignment are unknown.
class ItemList : public OggyBaseSe {
public:
    ItemList(int first, int second, const ItemListArguments& arguments);
    ~ItemList() override;
private:
    unsigned char m_unknown1f0[0x360];
};
static_assert(sizeof(ItemList) == 0x550, "observed ItemList allocation");
}}}  // namespace XG::Game::Menu
