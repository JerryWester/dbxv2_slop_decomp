#pragma once
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packets of one battle network event. Each wraps a fixed-size payload; the
// constructor from a payload and the destructor are called out of line by the
// event. GUESS: payload type names (their layouts belong to the event).
struct MobStateDokabakiData;  // 0xc bytes

// CPacketMobStateDokabaki : NetPacketBase (vtable dat_140f911e0).
class CPacketMobStateDokabaki : public NetPacketBase {
public:
    CPacketMobStateDokabaki(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketMobStateDokabaki(const MobStateDokabakiData* data);
    ~CPacketMobStateDokabaki() override;
    static CPacketMobStateDokabaki* Create(const void* data, int size);
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
