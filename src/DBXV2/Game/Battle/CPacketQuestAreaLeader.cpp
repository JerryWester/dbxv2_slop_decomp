#include "Game/Battle/NeAreaLeader.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketQuestAreaLeader::CPacketQuestAreaLeader(const QuestAreaLeaderData* data)
    : NetPacketBase(data, sizeof(QuestAreaLeaderData)) {
}

// External to the event's sends; inlined within this packet TU (#806).
CPacketQuestAreaLeader::~CPacketQuestAreaLeader() {
}

CPacketQuestAreaLeader* CPacketQuestAreaLeader::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketQuestAreaLeader(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
