#pragma once
#include "Game/MatchingLobby/INetworkEvent.h"

namespace XG {
namespace Game {
namespace MatchingLobby {

// GUESS: names. Views of the player profile blocks that the matching-lobby
// packets carry. Copying and assigning are external; the contents are unknown.
struct ProfileStatus {
    ProfileStatus(const ProfileStatus& other);             // 0x14071d410
    ProfileStatus& operator=(const ProfileStatus& other);  // 0x1407212c0

    unsigned char m_data00[0xa8];
    unsigned __int64 m_unknowna8;
    unsigned __int64 m_keyb0;      // the member table is keyed by it
    unsigned char m_unknownb8[0x28];
};
static_assert(sizeof(ProfileStatus) == 0xe0, "observed payload stride");

struct ProfileBlock5c {
    ProfileBlock5c(const ProfileBlock5c& other);             // 0x14071bdd0
    ProfileBlock5c& operator=(const ProfileBlock5c& other);  // 0x1407207a0

    unsigned char m_data00[0x5c];
};

struct ProfileBlock14 {
    ProfileBlock14(const ProfileBlock14& other);             // 0x14071e9c0
    ProfileBlock14& operator=(const ProfileBlock14& other);  // 0x140721c80

    unsigned char m_data00[0x14];
};

// The 0x710-byte record that the receivers unpack the blocks into.
struct MemberProfile {
    MemberProfile();  // 0x14071d9a0

    ProfileStatus m_status00;
    ProfileBlock5c m_blocke0;
    unsigned char m_unknown13c[0x12];
    ProfileBlock14 m_block14e;
    unsigned char m_unknown162[0x5ae];
};
static_assert(sizeof(MemberProfile) == 0x710, "observed local extent");

// Payload (0x160 bytes) of the member state and room event packets.
struct MemberProfileData {
    NetPacketHead m_head;
    short m_flags08;  // bit 0: the blocks are valid (room event)
    ProfileStatus m_status10;
    ProfileBlock14 m_blockf0;
    ProfileBlock5c m_block104;
};
static_assert(sizeof(MemberProfileData) == 0x160, "observed payload size");

}  // namespace MatchingLobby
}  // namespace Game
}  // namespace XG
