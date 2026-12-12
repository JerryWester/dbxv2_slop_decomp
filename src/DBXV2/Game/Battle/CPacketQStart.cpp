#include "Game/Battle/NeQStart.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketQStartClient::CPacketQStartClient(const QStartClientData* data)
    : NetPacketBase(data, sizeof(QStartClientData)) {
}

CPacketQStartHost::CPacketQStartHost(const QStartHostData* data)
    : NetPacketBase(data, sizeof(QStartHostData)) {
}

// External to the event's sends; inlined within this packet TU (#806).
CPacketQStartClient::~CPacketQStartClient() {
}

CPacketQStartHost::~CPacketQStartHost() {
}

CPacketQStartClient* CPacketQStartClient::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketQStartClient(data, size);
}

CPacketQStartHost* CPacketQStartHost::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketQStartHost(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
