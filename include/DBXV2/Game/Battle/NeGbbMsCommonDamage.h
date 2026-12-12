#pragma once
#include <cstring>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Eva/EmMath.h"
#include "Game/Battle/GBBMissionCommon.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// GUESS: names. Who dealt the damage and how much (0x18 bytes), argument of
// the mission object's damage virtual.
struct GbbMsDamageSource {
    GbbMsDamageSource()
        : m_unknown00(-1), m_unknown04(0xff), m_unknown08(-1), m_unknown0c(0.0f),
          m_unknown10(0), m_damage14(0.0f) {}

    int m_unknown00;
    unsigned char m_unknown04;
    int m_unknown08;
    float m_unknown0c;
    short m_unknown10;
    float m_damage14;
};
static_assert(sizeof(GbbMsDamageSource) == 0x18, "observed argument size");

// GUESS: names. One three-value entry of the hit (-1 when unused).
struct GbbMsHitEntry {
    short m_unknown00;
    short m_unknown02;
    signed char m_unknown04;
    unsigned char m_unknown05[3];
};

// GUESS: names. Hit description (0x130 bytes); only the fields the packet
// carries are known.
struct GbbMsDamageHit {
    GbbMsDamageHit() {
        m_vector00 = Eva::EmMathConst::vZero;
        m_vector10 = Eva::EmMathConst::vZero;
        m_vector20 = Eva::EmMathConst::vZero;
        m_unknown30 = -1;
        std::memset(&m_unknown34, 0, 0xf4);
    }

    Eva::EmVector m_vector00;
    Eva::EmVector m_vector10;
    Eva::EmVector m_vector20;
    int m_unknown30;
    int m_unknown34;                  // 0 or 1
    struct Part38 {                   // cleared as one block
        unsigned char m_unknown00[0x4c];
        int m_unknown4c;
        unsigned char m_unknown50[0x20];
    } m_part38;
    struct PartA8 {                   // cleared as one block
        short m_unknown00;
        unsigned char m_unknown02[0xa];
        short m_unknown0c;
        short m_unknown0e;
        GbbMsHitEntry m_entries10[3];
        unsigned char m_unknown28[0x58];
    } m_parta8;
};
static_assert(sizeof(GbbMsDamageHit) == 0x130, "observed argument size");

// Three packed floats. GUESS: name. The constructor matters: an array or a
// plain struct brings a /GS cookie into the senders.
struct GbbPacketVector {
    GbbPacketVector() {}

    float x, y, z;
};

// Packet type 0x77 payload (0x54 bytes).
struct GbbMsCommonDamageData {
    GbbMsCommonDamageData() {
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x77;
        m_key08.Reset();
    }

    NetPacketHead m_head;  // type 0x77
    GbbMissionKey m_key08;
    signed char m_source10;      // GbbMsDamageSource +0x00
    unsigned char m_source11;    // GbbMsDamageSource +0x04
    signed char m_hit12;         // GbbMsDamageHit +0x30
    signed char m_source13;      // GbbMsDamageSource +0x08
    float m_source14;            // GbbMsDamageSource +0x0c
    float m_damage18;            // GbbMsDamageSource +0x14
    GbbPacketVector m_vector1c;         // GbbMsDamageHit +0x00
    GbbPacketVector m_vector28;         // GbbMsDamageHit +0x10
    GbbPacketVector m_vector34;         // GbbMsDamageHit +0x20
    int m_hit40;                 // GbbMsDamageHit +0x84
    short m_source44;            // GbbMsDamageSource +0x10
    short m_hit46;               // GbbMsDamageHit +0xa8
    short m_hit48;               // GbbMsDamageHit +0xb4
    short m_hit4a;               // GbbMsDamageHit +0xb6
    short m_entry4c;             // first GbbMsHitEntry
    short m_entry4e;
    signed char m_entry50;
    unsigned char m_flag51;      // GbbMsDamageHit +0x34 is 1
};
static_assert(sizeof(GbbMsCommonDamageData) == 0x54, "observed payload size");

// CPacketGbbMsCmnDamage : NetPacketBase (vtable dat_140f8ff68).
class CPacketGbbMsCmnDamage : public NetPacketBase {
public:
    CPacketGbbMsCmnDamage(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketGbbMsCmnDamage(const GbbMsCommonDamageData* data);
    ~CPacketGbbMsCmnDamage() override;
    int vf01() override;  // ICF shared_vfunc_14020EF10 (Gbb packets)
    static CPacketGbbMsCmnDamage* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeGbbMsCommonDamage : INetworkBroadcast : INetworkEvent (vtable
// dat_140f8fe90), plus Singleton<NeGbbMsCommonDamage> at +0x40 (vtable
// dat_140f8ff08 in the constructor; instance dat_141581318). Carries a hit on
// a Gbb mission object to the same object on other machines.
class NeGbbMsCommonDamage : public INetworkBroadcast,
                            public XG::Singleton<NeGbbMsCommonDamage> {
public:
    NeGbbMsCommonDamage();
    ~NeGbbMsCommonDamage() override {}

    // ICF body shared_vfunc_1401DAE10 (inlined into the constructor).
    void vf01() override { INetworkBroadcast::vf01(); }
    void vf04(Job::HandlePrefix* job) override;  // ICF empty 0x14001f580
    int vf06(NetPacketBase* packet) override;    // 0x140218390
    int GetPacketType() override;                // 0x140218380

    // GUESS: names. Conversion between the hit arguments and the payload.
    static void Pack(GbbMsCommonDamageData* data, const GbbMsDamageSource* source,
                     const GbbMsDamageHit* hit);   // 0x1402180d0
    static void Unpack(GbbMsDamageSource* source, GbbMsDamageHit* hit,
                       const GbbMsCommonDamageData* data);  // 0x1402181b0

    // GUESS: names. Broadcast sends the damage alone as the source (command 2)
    // to everyone; Request (command 1) runs on or goes to the local player's slot.
    void Broadcast(const GBBMissionCommon* mission, float damage,
                   const GbbMsDamageHit* hit);  // 0x1402184f0
    void Request(const GBBMissionCommon* mission, const GbbMsDamageSource* source,
                 const GbbMsDamageHit* hit);  // 0x1402186f0
};

inline void NeGbbMsCommonDamage::Pack(GbbMsCommonDamageData* data,
                                      const GbbMsDamageSource* source,
                                      const GbbMsDamageHit* hit) {
    if (source == nullptr || hit == nullptr) {
        return;
    }
    data->m_source10 = static_cast<signed char>(source->m_unknown00);
    data->m_source11 = source->m_unknown04;
    data->m_source13 = static_cast<signed char>(source->m_unknown08);
    data->m_source14 = source->m_unknown0c;
    data->m_source44 = source->m_unknown10;
    data->m_damage18 = source->m_damage14;
    data->m_vector1c.x = hit->m_vector00.x;
    data->m_vector1c.y = hit->m_vector00.y;
    data->m_vector1c.z = hit->m_vector00.z;
    data->m_vector28.x = hit->m_vector10.x;
    data->m_vector28.y = hit->m_vector10.y;
    data->m_vector28.z = hit->m_vector10.z;
    data->m_vector34.x = hit->m_vector20.x;
    data->m_vector34.y = hit->m_vector20.y;
    data->m_vector34.z = hit->m_vector20.z;
    data->m_hit12 = static_cast<signed char>(hit->m_unknown30);
    data->m_flag51 = hit->m_unknown34 == 1;
    data->m_hit40 = hit->m_part38.m_unknown4c;
    data->m_hit46 = hit->m_parta8.m_unknown00;
    data->m_hit48 = hit->m_parta8.m_unknown0c;
    data->m_hit4a = hit->m_parta8.m_unknown0e;
    data->m_entry4c = hit->m_parta8.m_entries10[0].m_unknown00;
    data->m_entry4e = hit->m_parta8.m_entries10[0].m_unknown02;
    data->m_entry50 = hit->m_parta8.m_entries10[0].m_unknown04;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
