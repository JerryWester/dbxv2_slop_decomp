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

struct ProfileBlock12 {
    ProfileBlock12(const ProfileBlock12& other);             // 0x14071e980

    unsigned char m_data00[0x12];
};

struct ProfileBlock02 {
    ProfileBlock02(const ProfileBlock02& other);             // 0x14071df40

    unsigned char m_data00[2];
};

struct ProfileBlock8c {
    ProfileBlock8c(const ProfileBlock8c& other);             // 0x14071ea20

    unsigned char m_data00[0x8c];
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

// Payload (0x160 bytes) of the room event packet (type 1).
struct MemberProfileData {
    NetPacketHead m_head;
    short m_flags08;  // bit 0: the blocks are valid
    ProfileStatus m_status10;
    ProfileBlock14 m_blockf0;
    ProfileBlock5c m_block104;
};
static_assert(sizeof(MemberProfileData) == 0x160, "observed payload size");

// Payload (0x120 bytes) of the profile packet (type 8).
struct ProfileData {
    NetPacketHead m_head;
    unsigned __int64 m_unknown08;
    ProfileBlock5c m_block10;
    ProfileBlock12 m_block6c;
    ProfileBlock14 m_block7e;
    ProfileBlock02 m_block92;
    ProfileBlock8c m_block94;
};
static_assert(sizeof(ProfileData) == 0x120, "observed payload size");

// Payload (0x100 bytes) of the tournament profile packet.
struct ProfileTournamentData {
    NetPacketHead m_head;
    unsigned char m_block08[0xf8];
};
static_assert(sizeof(ProfileTournamentData) == 0x100, "observed payload size");

// The record block is opaque: only its copy is known.
struct ProfileRecordItem {
    ProfileRecordItem(const ProfileRecordItem& other);  // 0x1406a5df0

    unsigned char m_data00[4];
};

struct ProfileRecordBlock {
    ProfileRecordBlock(const ProfileRecordBlock& other);  // 0x140466b00

    ProfileRecordItem m_items00[40];
    unsigned char m_dataa0[0x118];
    int m_unknown1b8;
    short m_unknown1bc;
    short m_unknown1be;
    unsigned char m_unknown1c0;
};

// Payload (0x1d8 bytes) of the record profile packet.
struct ProfileRecordData {
    NetPacketHead m_head;
    unsigned __int64 m_unknown08;
    ProfileRecordBlock m_block10;
};
static_assert(sizeof(ProfileRecordData) == 0x1d8, "observed payload size");

}  // namespace MatchingLobby
}  // namespace Game
}  // namespace XG
