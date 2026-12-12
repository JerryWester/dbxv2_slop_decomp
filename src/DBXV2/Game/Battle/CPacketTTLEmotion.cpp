#include "Game/Battle/NeTTLEmotion.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketTTLEmotion::CPacketTTLEmotion(const TTLEmotionData* data)
    : NetPacketBase(data, sizeof(TTLEmotionData)) {
}

// External in the event TU; inlined into the packet deleting wrapper with /Ob2 (#910).
CPacketTTLEmotion::~CPacketTTLEmotion() {
}

CPacketTTLEmotion* CPacketTTLEmotion::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketTTLEmotion(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
