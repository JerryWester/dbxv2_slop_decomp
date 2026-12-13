#pragma once
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packets of one battle network event. Each wraps a fixed-size payload; the
// constructor from a payload and the destructor are called out of line by the
// event. GUESS: payload type names (their layouts belong to the event).
struct AvaterData;  // 0xac bytes

// CPacketAvater : NetPacketBase (vtable dat_140f8bdb8).
class CPacketAvater : public NetPacketBase {
public:
    CPacketAvater(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketAvater(const AvaterData* data);
    ~CPacketAvater() override;
    static CPacketAvater* Create(const void* data, int size);
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
