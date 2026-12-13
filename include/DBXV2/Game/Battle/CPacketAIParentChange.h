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

// Payload of packet type 0x34 (change result), 0x14 bytes. GUESS: field
// names. Built without a constructor (NeAIParentConfirm's reply handler
// keeps its /GS cookie).
struct AIParentChangeResultData {
    void SetValue(int value) { m_value0c = static_cast<short>(value); }

    NetPacketHead m_head;   // type 0x34
    int m_parent08;         // the new parent's +0x27cc
    short m_value0c;        // the new parent's +0x44
    short m_result0e;       // 1
    short m_mob10;          // -1 for none
    unsigned char m_unknown12;
};
static_assert(sizeof(AIParentChangeResultData) == 0x14, "observed payload size");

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
