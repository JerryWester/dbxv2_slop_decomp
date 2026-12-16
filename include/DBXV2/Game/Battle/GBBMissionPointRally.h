#pragma once
#include "Game/Battle/GBBMissionCommon.h"
#include "Game/Battle/GBBMsPointRallyObject.h"
#include "Game/Vfx/IVfxOwner.h"
#include <stddef.h>

namespace XG { namespace Game { namespace Battle {

// Minimum observed caller views; original nominal config/data types are unknown.
struct PointRallyConfig {
    unsigned char m_opaque00[8];
    signed char m_byte08;
    unsigned char m_byte09;
    signed char m_byte0a;
    unsigned char m_byte0b;
};
struct PointRallyData {
    short m_word00;
    unsigned char m_byte02;
    unsigned char m_opaque03[0x21];
    unsigned char m_region24[0x20]; // opaque address view, not an original payload type
    unsigned short m_word44;
    unsigned char m_opaque46[2];
    unsigned char m_region48[0x64]; // remaining opaque span up to the existing +0xac word
    unsigned int m_wordac;
    unsigned char m_opaqueb0[2];
    short m_wordb2;
};

// The shared Common declaration is a minimum prefix, not the original base size.
// The 0x18..0x3f fields below may belong to the original base. Their placement
// preserves the observed ABI without asserting that ownership boundary.
class GBBMissionPointRally : public GBBMissionCommon {
public:
    GBBMissionPointRally(void* context, const PointRallyConfig* config);
    GBBMissionPointRally(int arg1, unsigned char arg2, unsigned char arg3,
                        unsigned char id, void* context);
    ~GBBMissionPointRally() override;
    void vf01(float value) override; // temporary-container nominal API remains partial
    void vf05() override; // declaration-only folded/unknown slots, no body credit
    void vf06() override;
    void vf07() override;
    void vf08() override;
    void vf09() override;
    void vf10() override;
    void vf11() override;
    void vf12() override;
    void vf13() override;
    void vf14(int session, unsigned char command, const GbbMsCommandArgs* args) override;
    void vf15(int session, unsigned char command, const GbbMsDamageSource* source,
              const GbbMsDamageHit* hit) override;
    void vf16() override;
    void vf17() override;
    bool vf18(const void* config) override; // minimum config caller ABI; original nominal type unknown

    unsigned int m_word18;
    int m_word1c;
    int m_word20;
    unsigned char m_opaque24[0x1c];
    GBBMsPointRallyObject* m_resource40;
    signed char m_count48;
    unsigned char m_padding49[7];
    GBBMsPointRallyObject* m_resources50[64];
    GBBMsPointRallyObject* m_resource250;
    float m_value258;
    unsigned char m_padding25c[4];
    PointRallyData* m_data260;
    Vfx::IVfxOwner* m_owner268;
};
static_assert(offsetof(GBBMissionPointRally, m_word1c) == 0x1c, "observed word offset");
static_assert(offsetof(GBBMissionPointRally, m_resource40) == 0x40, "observed resource offset");
static_assert(offsetof(GBBMissionPointRally, m_resources50) == 0x50, "observed array offset");
static_assert(offsetof(GBBMissionPointRally, m_owner268) == 0x268, "last observed pointer; allocation extent unknown");

}}}
