#pragma once
#include <cstring>
#include <cstddef>
#include "Game/Battle/INetworkEvent.h"
#include "Game/Battle/NeBattlePlayer.h"

namespace XG { namespace Game { namespace Battle {

// Caller views of the Combination controller records. Original nominal types,
// semantics of opaque fields, and any larger controller-owned objects are unknown.
// Field-wise loops below are deliberate: retail clears these ranges as arrays
// (vectorized all-ones/zero stores, /GS-guarded locals, immediate 2-byte -1
// stores), which memset or scalar fields do not reproduce (#1125).

// Element of the leading index table. The empty constructor matters: the
// clearing loop is then vectorized into retail's 16-byte all-ones stores.
struct CombiSnapshotEntry {
    CombiSnapshotEntry() {}
    int m_value;
};

struct CombiDisconnectSnapshot {
    CombiDisconnectSnapshot() {
        std::memset(this, 0, sizeof(*this));
        for (int i = 0; i < 12; ++i) m_entries00[i].m_value = -1;
        m_unknown30 = m_unknown34 = m_unknown38 = -1;
        m_value44 = m_unknown48 = -1;
        for (int i = 0; i < 2; ++i) m_unknown78[i] = -1;
        m_scale88[0] = 1.0f;
        m_scale88[1] = 1.0f;
        m_scale88[2] = 1.0f;
        m_scale88[3] = 0.0f;
    }
    // sub_140107830: participant 0 or 1 of the combination (GUESS: meaning).
    NeBattlePlayer* Func107830(int index);
    CombiSnapshotEntry m_entries00[12];
    int m_unknown30, m_unknown34, m_unknown38;
    unsigned char m_unknown3c[8];
    short m_value44;
    unsigned char m_unknown46[2];
    short m_unknown48;
    unsigned char m_unknown4a[0x2e];
    signed char m_unknown78[2];
    unsigned char m_unknown7a[0x0e];
    float m_scale88[4];
};

struct CombiCombinationBody {
    // Applied after the containing wire record has been cleared.
    void Initialize() {
        for (int i = 0; i < 4; ++i) m_unknown00[i] = -1;
        for (int i = 0; i < 2; ++i) m_unknown10[i] = -1;
        m_unknown12 = -1;
        m_unknown14 = 0;
        m_unknown18 = -1;
        // +0x1a is left to the record clear; retail stores only +0x18 and +0x1c.
        m_unknown1c = 0;
        m_unknown1e = -1;
        for (int i = 0; i < 10; ++i) m_unknown20[i] = 0.0f;
        m_unknown48 = 0;
        for (int i = 0; i < 2; ++i) m_unknown4c[i] = -1;
        m_unknown4e = 0;
        for (int i = 0; i < 2; ++i) m_unknown50[i] = 0;
        m_scale58[0] = 0.0f;
        m_scale58[1] = 1.0f;
        m_scale58[2] = 1.0f;
        m_scale58[3] = 1.0f;
        m_value6c = m_session6e = -1;
    }
    int m_unknown00[4];
    signed char m_unknown10[2];
    char m_unknown12;
    unsigned char m_unknown13;
    int m_unknown14;
    short m_unknown18, m_unknown1a, m_unknown1c, m_unknown1e;
    float m_unknown20[10];
    int m_unknown48;
    signed char m_unknown4c[2];
    unsigned char m_unknown4e, m_unknown4f;
    int m_unknown50[2];
    float m_scale58[4];
    int m_unknown68;
    short m_value6c, m_session6e;
    int m_unknown70;

    // NeSystemCombination::vf03 clears three signed player-index bytes at
    // +0x04..+0x06; their nominal declaration inside the first words is unknown.
    signed char* Members04() { return reinterpret_cast<signed char*>(m_unknown00) + 4; }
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

// Type-0x60 request payload. Not a constructor: retail's resets of the
// pending records build it in a /GS-guarded local.
struct CombiCombinationReqData {
    void Reset() {
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x60;
        m_head.m_session02 = -1;
        m_body08.Initialize();
    }
    NetPacketHead m_head;
    CombiCombinationBody m_body08;
};

// NeSystemCombination pending record (stride 0x7c). The constructor clears
// the header suffix before the reset, as constructed in place by the event.
struct CombiCombinationPending {
    CombiCombinationPending() {
        m_data.m_head.m_unknown03 = 0;
        m_data.m_head.m_sequence04 = 0;
        m_data.m_head.m_unknown01 = 0;
        m_data.Reset();
    }
    void Clear();  // sub_14020d780
    CombiCombinationReqData m_data;
};

static_assert(sizeof(CombiDisconnectSnapshot) == 0x98, "observed initialized snapshot range");
static_assert(offsetof(CombiDisconnectSnapshot, m_value44) == 0x44, "observed snapshot field");
static_assert(offsetof(CombiDisconnectSnapshot, m_scale88) == 0x88, "observed float defaults");
static_assert(sizeof(CombiCombinationBody) == 0x74, "observed wire body range");
static_assert(offsetof(CombiCombinationBody, m_value6c) == 0x6c, "observed wire field");
static_assert(sizeof(CombiCombinationNtcData) == 0x7c, "fixed-size packet boundary");
static_assert(sizeof(CombiCombinationReqData) == 0x7c, "fixed-size packet boundary");
static_assert(sizeof(CombiCombinationPending) == 0x7c, "observed pending record stride");

}}}
