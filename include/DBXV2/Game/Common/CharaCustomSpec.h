#pragma once
#include "Game/Common/EgcDefaultConverter.h"
#include "Game/Common/CharaCustomDefault.h"

namespace XG { namespace Game { namespace Common {
// Observed 0x78-byte table row. Ranges target the matching PSC offsets;
// numeric names avoid assigning unproved gameplay meanings to the values.
struct CharaCustomSpecEntry {
    int id;
    float range18[2], range20[2];
    unsigned int bits24;
    float range34[2];
    unsigned int bits38, bits3c, bits40, bits44, bits48;
    unsigned int bits70, bits74, bits78, bits7c;
    float range50[2], range54[2], range58[2], range5c[2];
    unsigned int bits60, bits64, bits68, bits6c, bitsc4;
};
static_assert(sizeof(CharaCustomSpecEntry) == 0x78, "native row stride");
static_assert(offsetof(CharaCustomSpecEntry, bits70) == 0x34 &&
              offsetof(CharaCustomSpecEntry, range50) == 0x44 &&
              offsetof(CharaCustomSpecEntry, bitsc4) == 0x74, "native input offsets");

class CharaCustomSpec : public EgcDefaultConverter {
public:
    CharaCustomSpec();
    ~CharaCustomSpec() override;
    // Updates only the observed payload fields of an existing PSC record.
    // Negative or absent ids leave it unchanged. Names are inferred.
    void Apply(PscSpec* output, int id, int level) const;
};
static_assert(sizeof(CharaCustomSpec) == 0x10, "embedded subobject extent");
}}}
