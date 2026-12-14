#include "Game/Battle/NeSystemChat.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketSystemChat::CPacketSystemChat(const SystemChatData* data)
    : NetPacketBase(data, sizeof(SystemChatData)) {
}

// External to the event's sends; inlined within this packet TU (#806).
CPacketSystemChat::~CPacketSystemChat() {
}

CPacketSystemChat* CPacketSystemChat::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketSystemChat(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
