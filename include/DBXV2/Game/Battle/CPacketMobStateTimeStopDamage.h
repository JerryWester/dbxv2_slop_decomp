#pragma once
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packets of one battle network event. Each wraps a fixed-size payload; the
// constructor from a payload and the destructor are called out of line by the
// event. GUESS: payload type names (their layouts belong to the event).
struct MobStateTimeStopDamageData;  // 0xc bytes

// CPacketMobStateTimeStopDamage : NetPacketBase (vtable dat_140f917b8).
class CPacketMobStateTimeStopDamage : public NetPacketBase {
public:
    CPacketMobStateTimeStopDamage(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketMobStateTimeStopDamage(const MobStateTimeStopDamageData* data);
    ~CPacketMobStateTimeStopDamage() override;
    static CPacketMobStateTimeStopDamage* Create(const void* data, int size);
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
