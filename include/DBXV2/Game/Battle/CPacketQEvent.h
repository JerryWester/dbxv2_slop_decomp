#pragma once
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packets of one battle network event. Each wraps a fixed-size payload; the
// constructor from a payload and the destructor are called out of line by the
// event. GUESS: payload type names (their layouts belong to the event).
struct QEventData;  // 0x14 bytes

// CPacketQEvent : NetPacketBase (vtable dat_140f91cf8).
class CPacketQEvent : public NetPacketBase {
public:
    CPacketQEvent(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketQEvent(const QEventData* data);
    ~CPacketQEvent() override;
    static CPacketQEvent* Create(const void* data, int size);
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
