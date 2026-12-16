#pragma once
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

struct GbbMsCommandArgs;
struct GbbMsDamageHit;
struct GbbMsDamageSource;

// Declaration view of the Gbb mission base class (RTTI GBBMissionCommon,
// derived by GBBMissionObjectBreak and GBBMissionPointRally), as seen by the
// NeGbbMs* network events. GUESS: member and virtual names.
class GBBMissionCommon {
public:
    GBBMissionCommon(); // external constructor identity observed by #1233 callers
    virtual ~GBBMissionCommon();
    virtual void vf01(float value); // #1233 minimum caller ABI; original nominal API unproved
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual void vf10();
    virtual void vf11();
    virtual void vf12();
    virtual void vf13();
    // Runs a network command (NeGbbMsCommonCommand).
    virtual void vf14(int session, unsigned char command, const GbbMsCommandArgs* args);
    // Takes a network hit (NeGbbMsCommonDamage).
    virtual void vf15(int session, unsigned char command, const GbbMsDamageSource* source,
                      const GbbMsDamageHit* hit);

    // Slots 16..18 are present in the exact Common/PointRally RTTI tables.
    virtual void vf16();
    virtual void vf17();
    virtual bool vf18(const void* config); // minimum caller ABI; original constness/type unknown

    void ReceiveSyncReply(short session);  // sub_1401a3dc0

    unsigned char m_unknown08[4];
    int m_unknown0c;       // compared with the key on receive
    unsigned char m_id10;  // key of the mission table
    unsigned char m_unknown11;
    unsigned char m_unknown12;
};

// GUESS: names. Mission table (an unordered_map keyed by one byte).
struct GbbMissionTable {
    GBBMissionCommon* Find(unsigned char id);  // sub_1401a4fd0
    // Any sync payload (head plus GbbMissionKey); the mission found by the key
    // reads the rest.
    int ApplySync(const void* data);  // sub_1401a4580
};

// GUESS: names. Battle system (dat_1415681c0).
struct GbbMissionBattleSystem {
    int IsGbb();  // sub_140155f70
    unsigned char m_unknown0000[0xf2b0];
    GbbMissionTable m_missionsf2b0;  // +0xf2b0
};

// The eight bytes after the head in the NeGbbMs* payloads: which mission object
// the packet is for, plus the command byte of NeGbbMsCommonCommand.
struct GbbMissionKey {
    void Reset() {
        m_unknown00 = 0;
        m_mission01 = 0;
        m_unknown02 = -1;
        m_unknown03 = 0xff;
        m_unknown05 = -1;
        m_unknown06 = -1;
        m_unknown07 = -1;
        m_command04 = 0;
    }
    // An int parameter keeps the retail dword load (see SetSession).
    void SetUnknown02(int value) { m_unknown02 = static_cast<signed char>(value); }

    unsigned char m_unknown00;
    unsigned char m_mission01;  // GBBMissionCommon +0x10
    signed char m_unknown02;    // GBBMissionCommon +0x0c
    unsigned char m_unknown03;  // GBBMissionCommon +0x12
    unsigned char m_command04;
    signed char m_unknown05;    // separate fields: an array brings in a /GS cookie
    signed char m_unknown06;
    signed char m_unknown07;
};
static_assert(sizeof(GbbMissionKey) == 8, "observed payload part");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
