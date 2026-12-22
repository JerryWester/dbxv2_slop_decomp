#pragma once
#include "Game/Common/Procedure/Single.h"

namespace XG {
namespace Eva {
class EmDrawContext;
}
namespace Game {
namespace Menu {

// Logo sequence at the start of the game (vtable 0x1410bf9d0). Only its size
// and the members that Event::Logo uses are recovered. GUESS: method names.
class Logo : public Common::Procedure::Single<Logo> {
public:
    Logo();           // 0x14057ee80
    virtual ~Logo();  // 0x14057ef70
    void Step();                          // 0x1404d2510, shared by several menus
    void Draw(Eva::EmDrawContext* context);  // 0x14057f120
    int GetFinished() const;              // ICF 0x1402b7240

private:
    unsigned char m_unk48[0x38];
};
static_assert(sizeof(Logo) == 0x80, "logo menu inside its event phase");

}  // namespace Menu
}  // namespace Game
}  // namespace XG
