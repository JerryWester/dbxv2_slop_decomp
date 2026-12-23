#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game {
namespace Common { namespace Message { struct MsgData; } }
namespace Menu {
// Popup of the result screen with three values of an event and their labels.
// RTTI names OggyBaseSe as the only parent; vtable 0x1410e2770. GUESS: method
// and member names.
class PopupEventScore : public OggyBaseSe {
public:
    PopupEventScore();                  // 0x140675380
    ~PopupEventScore() override {}      // inlined in ??_G 0x140675430
    void vf09(float elapsed) override;  // 0x140675580, folded with PopupGetItem's

    void SetScore(int value0, int value1, int value2, const Common::Message::MsgData* messages);  // 0x140675480

private:
    int m_is_set1f0;  // the movie runs after SetScore
};
static_assert(sizeof(PopupEventScore) == 0x200, "observed score allocation");
}}}  // namespace XG::Game::Menu
