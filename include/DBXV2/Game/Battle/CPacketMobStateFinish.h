#pragma once
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packets of one battle network event. Each wraps a fixed-size payload; the
// constructor from a payload and the destructor are called out of line by the
// event. GUESS: payload type names (their layouts belong to the event).
struct MobStateFinishData;  // 0x10 bytes

// CPacketMobStateFinish : NetPacketBase (vtable dat_140f91268).
class CPacketMobStateFinish : public NetPacketBase {
public:
    CPacketMobStateFinish(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketMobStateFinish(const MobStateFinishData* data);
    ~CPacketMobStateFinish() override;
    static CPacketMobStateFinish* Create(const void* data, int size);
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
