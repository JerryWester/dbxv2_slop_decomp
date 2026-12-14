#pragma once
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packets of one battle network event. Each wraps a fixed-size payload; the
// constructor from a payload and the destructor are called out of line by the
// event. GUESS: payload type names (their layouts belong to the event).
struct MobStateJustGuardData;  // 0xc bytes

// CPacketMobStateJustGuard : NetPacketBase (vtable dat_140f912f0).
class CPacketMobStateJustGuard : public NetPacketBase {
public:
    CPacketMobStateJustGuard(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketMobStateJustGuard(const MobStateJustGuardData* data);
    ~CPacketMobStateJustGuard() override;
    static CPacketMobStateJustGuard* Create(const void* data, int size);
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
