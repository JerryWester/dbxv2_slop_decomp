#pragma once
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packets of one battle network event. Each wraps a fixed-size payload; the
// constructor from a payload and the destructor are called out of line by the
// event. GUESS: payload type names (their layouts belong to the event).
struct MobStatePlayerRaidHypnoDamageBreakData;  // 0xc bytes

// CPacketMobStatePlayerRaidHypnoDamageBreak : NetPacketBase (vtable dat_140f91510).
class CPacketMobStatePlayerRaidHypnoDamageBreak : public NetPacketBase {
public:
    CPacketMobStatePlayerRaidHypnoDamageBreak(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketMobStatePlayerRaidHypnoDamageBreak(const MobStatePlayerRaidHypnoDamageBreakData* data);
    ~CPacketMobStatePlayerRaidHypnoDamageBreak() override;
    static CPacketMobStatePlayerRaidHypnoDamageBreak* Create(const void* data, int size);
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
