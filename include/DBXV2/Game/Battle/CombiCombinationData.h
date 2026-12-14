#pragma once
#include <cstring>
#include <cstddef>
#include "Game/Battle/INetworkEvent.h"

namespace XG { namespace Game { namespace Battle {

// Caller views of the Combination controller records. Original nominal types,
// semantics of opaque fields, and any larger controller-owned objects are unknown.
struct CombiDisconnectSnapshot {
    CombiDisconnectSnapshot() {
        std::memset(this, 0, sizeof(*this));
        std::memset(m_unknown00, 0xff, sizeof(m_unknown00));
        m_unknown30 = m_unknown34 = m_unknown38 = -1;
        m_value44 = m_unknown48 = m_unknown78 = -1;
        m_scale88[0] = m_scale88[1] = m_scale88[2] = 1.0f;
    }
    unsigned char m_unknown00[0x30];
    int m_unknown30, m_unknown34, m_unknown38;
    unsigned char m_unknown3c[8];
    short m_value44;
    unsigned char m_unknown46[2];
    short m_unknown48;
    unsigned char m_unknown4a[0x2e];
    short m_unknown78;
    unsigned char m_unknown7a[0x0e];
    float m_scale88[4];
};

struct CombiCombinationBody {
    // Applied after the containing wire record has been cleared.
    void Initialize() {
        m_unknown00[0] = m_unknown00[1] = m_unknown00[2] = m_unknown00[3] = -1;
        m_unknown10 = -1;
        m_unknown12 = -1;
        m_unknown14 = 0;
        m_unknown18 = -1;
        m_unknown1a = m_unknown1c = 0;
        m_unknown1e = -1;
        std::memset(m_unknown20, 0, sizeof(m_unknown20));
        m_unknown48 = 0;
        m_unknown4c = -1;
        m_unknown4e = 0;
        std::memset(m_unknown50, 0, sizeof(m_unknown50));
        m_scale58[0] = 0.0f;
        m_scale58[1] = m_scale58[2] = m_scale58[3] = 1.0f;
        m_value6c = m_session6e = -1;
    }
    int m_unknown00[4];
    short m_unknown10;
    char m_unknown12;
    unsigned char m_unknown13;
    int m_unknown14;
    short m_unknown18, m_unknown1a, m_unknown1c, m_unknown1e;
    unsigned char m_unknown20[0x28];
    int m_unknown48;
    short m_unknown4c;
    unsigned char m_unknown4e, m_unknown4f;
    unsigned char m_unknown50[8];
    float m_scale58[4];
    int m_unknown68;
    short m_value6c, m_session6e;
    int m_unknown70;
};

struct CombiCombinationNtcData {
    CombiCombinationNtcData() {
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x61;
        m_head.m_session02 = -1;
        m_body08.Initialize();
    }
    NetPacketHead m_head;
    CombiCombinationBody m_body08;
};

static_assert(sizeof(CombiDisconnectSnapshot) == 0x98, "observed initialized snapshot range");
static_assert(offsetof(CombiDisconnectSnapshot, m_value44) == 0x44, "observed snapshot field");
static_assert(offsetof(CombiDisconnectSnapshot, m_scale88) == 0x88, "observed float defaults");
static_assert(sizeof(CombiCombinationBody) == 0x74, "observed wire body range");
static_assert(offsetof(CombiCombinationBody, m_value6c) == 0x6c, "observed wire field");
static_assert(sizeof(CombiCombinationNtcData) == 0x7c, "fixed-size packet boundary");

}}}
