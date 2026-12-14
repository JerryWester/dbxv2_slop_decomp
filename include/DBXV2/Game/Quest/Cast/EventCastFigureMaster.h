#pragma once
#include "Game/Quest/Cast/EventCastFigure.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Cast {

// RTTI EventCastFigureMaster (vtable dat_14110cd38): the figure that leads
// its group (state 4). It fills the lobby entry of its figure from its
// mob spec. GUESS: names.
class EventCastFigureMaster : public EventCastFigure {
public:
    EventCastFigureMaster();  // 0x1407d0460
    ~EventCastFigureMaster() override {}  // deleting 0x1407d0490

    void vf151(Lobby::LobbyCharaEntry* entry) override;  // 0x1407d04e0
};

}  // namespace Cast
}  // namespace Quest
}  // namespace Game
}  // namespace XG
