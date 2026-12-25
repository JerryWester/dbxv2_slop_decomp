#include "Game/Quest/Cast/EventCastPlayer.h"

#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Cast {

EventCastPlayer::EventCastPlayer() : m_local5d0(0) {}

__int64 EventCastPlayer::vf86() {
    return Get4a0();
}

void EventCastPlayer::vf115(const CastData* data, EventMobSpec* spec) {
    m_state354 = 0;
    m_state358 = 0;
    m_local5d0 = 0;
}

int EventCastPlayer::vf73(int player) {
    if (m_local5d0) {
        return 1;
    }
    return EventCastCom::vf73(player);
}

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
