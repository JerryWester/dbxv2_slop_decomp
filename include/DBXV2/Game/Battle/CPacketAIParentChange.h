#pragma once
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packets of one battle network event. Each wraps a fixed-size payload; the
// constructor from a payload and the destructor are called out of line by the
// event. GUESS: payload type names (their layouts belong to the event).
struct AIParentChangeData;  // 0x18 bytes

// CPacketAIParentChange : NetPacketBase (vtable dat_140f8b4b8).
class CPacketAIParentChange : public NetPacketBase {
public:
    CPacketAIParentChange(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketAIParentChange(const AIParentChangeData* data);
    ~CPacketAIParentChange() override;
    static CPacketAIParentChange* Create(const void* data, int size);
};

struct AIParentChangeResultData;  // 0x14 bytes

// CPacketAIParentChangeResult : NetPacketBase (vtable dat_140f8b540).
class CPacketAIParentChangeResult : public NetPacketBase {
public:
    CPacketAIParentChangeResult(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketAIParentChangeResult(const AIParentChangeResultData* data);
    ~CPacketAIParentChangeResult() override;
    static CPacketAIParentChangeResult* Create(const void* data, int size);
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
