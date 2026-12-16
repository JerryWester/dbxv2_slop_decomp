#pragma once
#include "Game/Battle/GBBMissionCommon.h"
#include "Game/Battle/GBBMsObjectBreakObject.h"
#include <stddef.h>

namespace XG { namespace Game { namespace Battle {

// Bounded caller views only. Original nominal data types, allocation extents,
// array invariants and provider ownership remain unrecovered.
struct ObjectBreakConfig {
    unsigned char m_opaque00[8];
    signed char m_byte08;
    unsigned char m_byte09;
    signed char m_byte0a;
    unsigned char m_byte0b;
    unsigned char m_opaque0c[4];
    unsigned short m_word10;
};
struct ObjectBreakDescriptor {
    unsigned char m_opaque00[2];
    unsigned char m_byte02;
};
struct ObjectBreakData {
    short m_word00;
    unsigned char m_byte02;
    unsigned char m_opaque03[0x21];
    unsigned char m_byte24;
    unsigned char m_opaque25[3];
    unsigned char m_block28[0x20];
    unsigned short m_words48[32];
    signed char m_byte88;
    unsigned char m_opaque89[3];
    unsigned char m_block8c[0x20];
    unsigned short m_wordsac[32];
    signed char m_byteec;
};
static_assert(offsetof(ObjectBreakData, m_block28) == 0x28, "observed data offset");
static_assert(offsetof(ObjectBreakData, m_byte88) == 0x88, "observed count byte");
static_assert(offsetof(ObjectBreakData, m_wordsac) == 0xac, "observed word table");
static_assert(offsetof(ObjectBreakData, m_byteec) == 0xec, "last observed byte");

// Common is a minimum prefix. The 0x18..0x3f words may belong to the original
// base; this view preserves offsets without asserting that ownership boundary.
class GBBMissionObjectBreak : public GBBMissionCommon {
public:
    GBBMissionObjectBreak(void* context, const ObjectBreakConfig* config);
    GBBMissionObjectBreak(int arg1, unsigned char arg2, unsigned char arg3,
                          unsigned char id, void* context);
    ~GBBMissionObjectBreak() override;
    void vf01(float value) override; // declaration-only own slot, extent unread
    void vf02() override;
    void vf05() override;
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
    bool vf18(const void* config) override; // existing Common caller ABI; original return type unproved

    unsigned int m_word18;
    int m_word1c;
    int m_word20;
    unsigned char m_opaque24[0x1c];
    ObjectBreakData* m_data40;
    const ObjectBreakDescriptor* m_descriptor48;
    GBBMsObjectBreakObject* m_object50;
};
static_assert(offsetof(GBBMissionObjectBreak, m_data40) == 0x40, "observed resource pointer");
static_assert(offsetof(GBBMissionObjectBreak, m_object50) == 0x50, "last observed pointer");

}}}
