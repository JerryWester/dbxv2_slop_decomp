#pragma once
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Common prefix of the NeQuestCast payloads (defined in NeQuestCast.h).
struct NePacketHead;

// The nine packets of NeQuestCast. Each wraps a payload of a fixed size;
// the constructor from a payload and the destructor are called out of line
// by NeQuestCast::vf04. GUESS: payload meanings follow the class names.
#define XG_QUEST_CAST_PACKET(name)                                         \
    class name : public NetPacketBase {                                    \
    public:                                                                \
        name(const void* data, int size) : NetPacketBase(data, size) {}    \
        explicit name(const NePacketHead* payload);                        \
        ~name() override;                                                  \
        static name* Create(const void* data, int size);                   \
    };
XG_QUEST_CAST_PACKET(CPacketQuestCast)  // vtable dat_140f8c7e0, payload 0x6c bytes
XG_QUEST_CAST_PACKET(CPacketQuestCast_AreaChange)  // vtable dat_140f8c868, payload 0x1c bytes
XG_QUEST_CAST_PACKET(CPacketQuestCast_Damage)  // vtable dat_140f8c8f0, payload 0x1c bytes
XG_QUEST_CAST_PACKET(CPacketQuestCast_Dead)  // vtable dat_140f8c978, payload 0x14 bytes
XG_QUEST_CAST_PACKET(CPacketQuestCast_Event)  // vtable dat_140f8ca00, payload 0x20 bytes
XG_QUEST_CAST_PACKET(CPacketQuestCast_Paramater)  // vtable dat_140f8ca88, payload 0x1c bytes
XG_QUEST_CAST_PACKET(CPacketQuestCast_Rebirth)  // vtable dat_140f8cb10, payload 0x14 bytes
XG_QUEST_CAST_PACKET(CPacketQuestCast_Replace)  // vtable dat_140f8cb98, payload 0x18 bytes
XG_QUEST_CAST_PACKET(CPacketQuestCast_RisanParentChange)  // vtable dat_140f8cc20, payload 0x18 bytes
#undef XG_QUEST_CAST_PACKET

}  // namespace Battle
}  // namespace Game
}  // namespace XG
