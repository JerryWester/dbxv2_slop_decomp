#pragma once
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packets of one battle network event. Each wraps a fixed-size payload; the
// constructor from a payload and the destructor are called out of line by the
// event. GUESS: payload type names (their layouts belong to the event).
struct MobStateDamageStatsData;  // 0x1c bytes

// CPacketMobStateDamageStats : NetPacketBase (vtable dat_140f91158).
class CPacketMobStateDamageStats : public NetPacketBase {
public:
    CPacketMobStateDamageStats(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketMobStateDamageStats(const MobStateDamageStatsData* data);
    ~CPacketMobStateDamageStats() override;
    static CPacketMobStateDamageStats* Create(const void* data, int size);
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
