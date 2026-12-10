#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG {
namespace Game {
namespace Menu {
// Allocation view for the externally implemented dialog. RTTI/constructor
// establish BaseSe inheritance and callers allocate 0x3a0 bytes. The member
// layout, complete virtual interface and alignment are not recovered here.
class CmnDialog : public OggyBaseSe {
public:
    CmnDialog();
    ~CmnDialog() override;
private:
    unsigned char m_unknown230[0x170];
};
static_assert(sizeof(CmnDialog) == 0x3a0, "observed dialog allocation");
}  // namespace Menu
}  // namespace Game
}  // namespace XG
