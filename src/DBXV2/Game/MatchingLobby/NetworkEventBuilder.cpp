#include "Game/MatchingLobby/NetworkEventBuilder.h"

namespace XG { namespace Game { namespace MatchingLobby {

INetPacketFactory::~INetPacketFactory() {}

NetworkEventBuilder::NetworkEventBuilder()
    : m_events10(32), m_factories28(12) {
    Func4643E0();
}

NetworkEventBuilder::~NetworkEventBuilder() {}

}}}
