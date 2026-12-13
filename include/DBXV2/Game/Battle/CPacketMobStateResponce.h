#pragma once
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packets of one battle network event. Each wraps a fixed-size payload; the
// constructor from a payload and the destructor are called out of line by the
// event. GUESS: payload type names (their layouts belong to the event).
struct MobStateResponceData;  // 0x8 bytes

// CPacketMobStateResponce : NetPacketBase (vtable dat_140f91730).
class CPacketMobStateResponce : public NetPacketBase {
public:
    CPacketMobStateResponce(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketMobStateResponce(const MobStateResponceData* data);
    ~CPacketMobStateResponce() override;
    static CPacketMobStateResponce* Create(const void* data, int size);
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
