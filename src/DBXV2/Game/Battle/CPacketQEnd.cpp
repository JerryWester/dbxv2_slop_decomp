#include "Game/Battle/NeQEnd.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketQEndClient::CPacketQEndClient(const QEndClientData* data)
    : NetPacketBase(data, sizeof(QEndClientData)) {
}

CPacketQEndHost::CPacketQEndHost(const QEndHostData* data)
    : NetPacketBase(data, sizeof(QEndHostData)) {
}

// External to the event's sends; inlined within this packet TU (#806).
CPacketQEndClient::~CPacketQEndClient() {
}

CPacketQEndHost::~CPacketQEndHost() {
}

CPacketQEndClient* CPacketQEndClient::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketQEndClient(data, size);
}

CPacketQEndHost* CPacketQEndHost::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketQEndHost(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
