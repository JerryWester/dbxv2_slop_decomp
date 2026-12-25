#include "Game/Quest/Cast/EventCastPlayer.h"

#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Cast {

EventCastPlayer::EventCastPlayer() : m_local5d0(0) {}

int EventCastPlayer::IsLocal() {
    return m_local5d0;
}

void EventCastPlayer::SetTeamSide(int side) {
    EventCastCom::SetTeamSide(GetTeam());
    if (IsPlayerSide() || m_flags2f8.b19) {
        EventCastCom::SetTeamSide(side);
    }
}

}  // namespace Cast
}  // namespace Quest
}  // namespace Game
}  // namespace XG
